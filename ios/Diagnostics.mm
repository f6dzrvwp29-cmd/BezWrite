#import "Diagnostics.h"
#import <OSLog/OSLog.h>
#include "AppStorage.hpp"
#include "DiagnosticLog.hpp"
#include "StoragePaths.hpp"
#include <atomic>
#include <fcntl.h>
#include <mutex>
#include <sys/utsname.h>

namespace {
std::mutex logMutex;
int logDescriptor=-1;
NSURL* logDirectory;
NSURL* activeLog;
NSString* processRole;
NSString* storageFailure;
NSMutableArray<NSString*>* recentEvents;
std::atomic<bool> collecting=false;
constexpr NSUInteger retainedLogs=8;

NSArray<NSURL*>* sessionLogs() {
    if(!logDirectory)return @[];
    NSArray* urls=[NSFileManager.defaultManager contentsOfDirectoryAtURL:logDirectory includingPropertiesForKeys:@[NSURLIsRegularFileKey,NSURLIsSymbolicLinkKey,NSURLContentModificationDateKey] options:0 error:nil];
    NSMutableArray<NSURL*>* logs=[NSMutableArray new];
    for(NSURL* url in urls) {
        NSString* name=url.lastPathComponent;
        if(![name.pathExtension isEqualToString:@"log"]||(![name hasPrefix:@"app-"]&&![name hasPrefix:@"hud-"]))continue;
        NSNumber* regular=nil;NSNumber* symlink=nil;
        if(![url getResourceValue:&regular forKey:NSURLIsRegularFileKey error:nil]||!regular.boolValue)continue;
        if(![url getResourceValue:&symlink forKey:NSURLIsSymbolicLinkKey error:nil]||symlink.boolValue)continue;
        [logs addObject:url];
    }
    return [logs sortedArrayUsingComparator:^NSComparisonResult(NSURL* a,NSURL* b){
        NSDate* left=nil;NSDate* right=nil;
        [a getResourceValue:&left forKey:NSURLContentModificationDateKey error:nil];
        [b getResourceValue:&right forKey:NSURLContentModificationDateKey error:nil];
        return [(left?:NSDate.distantPast) compare:(right?:NSDate.distantPast)];
    }];
}
int createSession(NSString* role,NSURL* __strong* output) {
    if(!logDirectory)return -1;
    NSString* name=[NSString stringWithFormat:@"%@-%d-%@.log",role,getpid(),NSUUID.UUID.UUIDString];
    NSURL* url=[logDirectory URLByAppendingPathComponent:name];
    const int fd=open(url.fileSystemRepresentation,O_CREAT|O_EXCL|O_WRONLY|O_APPEND|O_CLOEXEC|O_NOFOLLOW,0600);
    if(fd<0){storageFailure=[NSString stringWithFormat:@"open log: errno %d",errno];return -1;}
    if(output)*output=url;
    NSArray<NSURL*>* logs=sessionLogs();NSUInteger remaining=logs.count;
    for(NSURL* old in logs) {
        if(remaining<=retainedLogs)break;
        if([old isEqual:activeLog]||[old isEqual:url])continue;
        if([NSFileManager.defaultManager removeItemAtURL:old error:nil])--remaining;
    }
    return fd;
}
NSString* environmentSummary() {
    struct utsname hardware{};uname(&hardware);
    NSBundle* bundle=NSBundle.mainBundle;
    return [NSString stringWithFormat:@"version=%@ build=%@ hardware=%s OS=%@ pid=%d uid=%u euid=%u gid=%u bundle=%@ home=%@",
        [bundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"]?:@"unknown",
        [bundle objectForInfoDictionaryKey:@"CFBundleVersion"]?:@"unknown",hardware.machine,
        NSProcessInfo.processInfo.operatingSystemVersionString,getpid(),unsigned(getuid()),unsigned(geteuid()),unsigned(getgid()),bundle.bundlePath,NSHomeDirectory()];
}
}

void BWDiagnosticEvent(NSString* stage,NSString* detail) {
    std::lock_guard lock(logMutex);
    if(!recentEvents)recentEvents=[NSMutableArray new];
    NSString* text=[(detail?:@"") stringByReplacingOccurrencesOfString:@"\n" withString:@"\\n"];
    if(text.length>4096)text=[[text substringToIndex:4096] stringByAppendingString:@" [truncated]"];
    NSString* record=[NSString stringWithFormat:@"%@ [%@ pid=%d] %@: %@\n",NSDate.date,processRole?:@"uninitialized",getpid(),stage?:@"event",text];
    [recentEvents addObject:record];if(recentEvents.count>64)[recentEvents removeObjectAtIndex:0];
    NSData* bytes=[record dataUsingEncoding:NSUTF8StringEncoding allowLossyConversion:YES];
    std::error_code error;
    if(logDescriptor>=0&&!bezwrite::appendDiagnosticLog(logDescriptor,{static_cast<const char*>(bytes.bytes),bytes.length},error))
        storageFailure=[NSString stringWithFormat:@"append log: %s (%d)",error.message().c_str(),error.value()];
}

void BWDiagnosticsInitialize(NSString* role,NSURL* preferredDataDirectory,int inheritedDescriptor) {
    {
        std::lock_guard lock(logMutex);
        processRole=role;recentEvents=[NSMutableArray new];storageFailure=nil;
        if(logDescriptor>=0)close(logDescriptor);logDescriptor=-1;activeLog=nil;logDirectory=nil;
        if(inheritedDescriptor>=0) {
            // Duplicate to retain clear ownership; FD_CLOEXEC prevents further inheritance.
            logDescriptor=fcntl(inheritedDescriptor,F_DUPFD_CLOEXEC,3);
            if(logDescriptor<0)storageFailure=[NSString stringWithFormat:@"inherited log: errno %d",errno];
        }else {
            NSMutableArray<NSURL*>* candidates=[NSMutableArray new];
            NSError* rootError=nil;NSURL* root=bezwrite::writableDataDirectory(preferredDataDirectory,&rootError);
            if(root)[candidates addObject:root];
            else storageFailure=rootError.description?:@"No writable app directory";
            for(NSURL* base in candidates) {
                NSURL* directory=[base URLByAppendingPathComponent:@"BezWriteDiagnostics" isDirectory:YES];
                std::error_code error;
                if(!bezwrite::prepareDataDirectory(directory.fileSystemRepresentation,error)) {
                    storageFailure=[NSString stringWithFormat:@"directory %@: %s (%d)",directory.path,error.message().c_str(),error.value()];continue;
                }
                logDirectory=directory;logDescriptor=createSession(@"app",&activeLog);
                if(logDescriptor>=0)break;
            }
        }
    }
    BWDiagnosticEvent(@"session.begin",environmentSummary());
    BWDiagnosticEvent(@"storage",logDirectory.path?:@"inherited app-owned log descriptor");
    if(storageFailure)BWDiagnosticEvent(@"storage.warning",storageFailure);
}

int BWDiagnosticsCreateHUDLog() {
    std::lock_guard lock(logMutex);
    int fd=createSession(@"hud",nullptr);
    if(fd<0)return -1;
    // Keep the source away from the readiness and diagnostic destination FDs.
    int source=fcntl(fd,F_DUPFD_CLOEXEC,200);close(fd);return source;
}

void BWDiagnosticsCaptureSystemLog() {
    if(collecting.exchange(true))return;
    struct Reset {~Reset(){collecting=false;}} reset;
    @try {
        BWDiagnosticEvent(@"system-log.scope",@"Current process only; GPU and access-denial filter. System-wide sandbox and code-signing decisions may be absent; zero matching records does not rule out an OS launch denial.");
        if(@available(iOS 15.0,macOS 12.0,*)) {
            NSError* error=nil;
            OSLogStore* store=[OSLogStore storeWithScope:OSLogStoreCurrentProcessIdentifier error:&error];
            if(!store){BWDiagnosticEvent(@"system-log.unavailable",error.description?:@"store returned nil");return;}
            OSLogPosition* start=[store positionWithDate:[NSDate dateWithTimeIntervalSinceNow:-60]];
            NSPredicate* filter=[NSPredicate predicateWithFormat:@"subsystem CONTAINS[c] 'metal' OR composedMessage CONTAINS[c] 'metal' OR composedMessage CONTAINS[c] 'gpu' OR composedMessage CONTAINS[c] 'agx' OR composedMessage CONTAINS[c] 'sandbox' OR composedMessage CONTAINS[c] 'denied'"];
            OSLogEnumerator* entries=[store entriesEnumeratorWithOptions:0 position:start predicate:filter error:&error];
            if(!entries){BWDiagnosticEvent(@"system-log.unavailable",error.description?:@"enumerator returned nil");return;}
            NSUInteger count=0;
            for(OSLogEntry* entry in entries) {
                if(count>=64)break;
                ++count;
                BWDiagnosticEvent(@"system-log",[NSString stringWithFormat:@"%@ %@",entry.date,entry.composedMessage]);
            }
            BWDiagnosticEvent(@"system-log.end",[NSString stringWithFormat:@"current-process matching records=%lu (maximum 64)",static_cast<unsigned long>(count)]);
        }else BWDiagnosticEvent(@"system-log.unavailable",@"OSLogStore current-process scope is unavailable");
    }@catch(NSException* exception){BWDiagnosticEvent(@"system-log.exception",exception.reason);}
}

NSString* BWDiagnosticsText() {
    BWDiagnosticsCaptureSystemLog();
    std::lock_guard lock(logMutex);
    NSMutableData* report=[NSMutableData new];
    auto add=[&](NSString* value){[report appendData:[value dataUsingEncoding:NSUTF8StringEncoding allowLossyConversion:YES]];};
    add([NSString stringWithFormat:@"BezWrite diagnostics\n%@\nExported %@\n\n",environmentSummary(),NSDate.date]);
    if(storageFailure)add([@"Storage warning: " stringByAppendingFormat:@"%@\n",storageFailure]);
    for(NSURL* url in sessionLogs()) {
        NSNumber* size=nil;
        if(![url getResourceValue:&size forKey:NSURLFileSizeKey error:nil]||size.unsignedLongLongValue>bezwrite::diagnosticLogLimit)continue;
        NSError* readError=nil;NSData* contents=[NSData dataWithContentsOfURL:url options:0 error:&readError];
        if(!contents){add([NSString stringWithFormat:@"\nUnreadable %@: %@\n",url.lastPathComponent,readError.description]);continue;}
        if(contents.length>bezwrite::diagnosticLogLimit)continue;
        add([NSString stringWithFormat:@"\n--- %@ ---\n",url.lastPathComponent]);
        if(contents.length==0&&[url.lastPathComponent hasPrefix:@"hud-"])
            add(@"No child log records. This file is created by the parent before spawn; its existence does not establish that the HUD process started.\n");
        [report appendData:contents];
    }
    add(@"\n--- recent app events (also retained if file writes failed) ---\n");
    for(NSString* record in recentEvents)add(record);
    NSString* text=[[NSString alloc]initWithData:report encoding:NSUTF8StringEncoding];
    return text?:[[NSString alloc]initWithData:report encoding:NSISOLatin1StringEncoding]?:@"BezWrite: diagnostic text unavailable";
}
NSURL* BWDiagnosticsSnapshot(NSError** error) {
    NSString* text=BWDiagnosticsText();
    NSURL* root=bezwrite::writableDataDirectory(nil,error);if(!root)return nil;
    NSURL* directory=[root URLByAppendingPathComponent:@"BezWriteDiagnosticExports" isDirectory:YES];
    if(!bezwrite::writableDataDirectory(directory,error))return nil;
    NSURL* output=[directory URLByAppendingPathComponent:@"BezWrite-diagnostics.txt"];
    if(![text writeToURL:output atomically:YES encoding:NSUTF8StringEncoding error:error])return nil;
    return output;
}
