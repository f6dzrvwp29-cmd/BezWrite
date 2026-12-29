#import "Diagnostics.h"
#import <OSLog/OSLog.h>
#include "AppStorage.hpp"
#include "DiagnosticLog.hpp"
#include "StoragePaths.hpp"
#include <atomic>
#include <fcntl.h>
#include <mutex>
#include <sys/utsname.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <uuid/uuid.h>
#include <chrono>

namespace {
std::mutex logMutex;
int logDescriptor=-1;
NSURL* logDirectory;
NSURL* activeLog;
NSString* processRole;
NSString* storageFailure;
NSMutableArray<NSString*>* recentEvents;
std::atomic<bool> collecting=false;
constexpr NSUInteger retainedLogs=16;
constexpr NSUInteger retainedEvents=512;
constexpr NSUInteger reportBudget=16*1024*1024;
std::uint64_t sequence=0,failedWrites=0,evictedEvents=0;
NSString* sessionID;
auto sessionStart=std::chrono::steady_clock::now();

NSString* executableIdentity() {
    const auto* header=_dyld_get_image_header(0);
    if(!header||header->magic!=MH_MAGIC_64)return @"Mach-O UUID unavailable";
    const auto* h=reinterpret_cast<const mach_header_64*>(header);
    const auto* cursor=reinterpret_cast<const unsigned char*>(h+1);
    std::size_t remaining=h->sizeofcmds;
    for(std::uint32_t i=0;i<h->ncmds&&remaining>=sizeof(load_command);++i) {
        const auto* command=reinterpret_cast<const load_command*>(cursor);
        if(command->cmdsize<sizeof(load_command)||command->cmdsize>remaining)break;
        if(command->cmd==LC_UUID&&command->cmdsize>=sizeof(uuid_command)) {
            char value[37]{};uuid_unparse_lower(reinterpret_cast<const uuid_command*>(cursor)->uuid,value);
            return [NSString stringWithFormat:@"uuid=%s cpu=%d subtype=%d executable=%@",value,h->cputype,h->cpusubtype,NSBundle.mainBundle.executablePath];
        }
        remaining-=command->cmdsize;cursor+=command->cmdsize;
    }
    return @"Mach-O LC_UUID unavailable";
}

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
    if(text.length>16384)text=[[text substringWithRange:[text rangeOfComposedCharacterSequencesForRange:NSMakeRange(0,16384)]] stringByAppendingString:@" [truncated]"];
    const double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-sessionStart).count();
    NSString* record=[NSString stringWithFormat:@"%@ [%@ pid=%d session=%@ seq=%llu elapsed=%.6f] %@: %@\n",NSDate.date,processRole?:@"uninitialized",getpid(),sessionID?:@"unknown",static_cast<unsigned long long>(++sequence),elapsed,stage?:@"event",text];
    [recentEvents addObject:record];if(recentEvents.count>retainedEvents){[recentEvents removeObjectAtIndex:0];++evictedEvents;}
    NSData* bytes=[record dataUsingEncoding:NSUTF8StringEncoding allowLossyConversion:YES];
    std::error_code error;
    if(logDescriptor<0){++failedWrites;return;}
    if(!bezwrite::appendDiagnosticLog(logDescriptor,{static_cast<const char*>(bytes.bytes),bytes.length},error)) {
        ++failedWrites;
        storageFailure=[NSString stringWithFormat:@"append log: %s (%d)",error.message().c_str(),error.value()];
    }
}

void BWDiagnosticsInitialize(NSString* role,NSURL* preferredDataDirectory,int inheritedDescriptor) {
    {
        std::lock_guard lock(logMutex);
        sessionID=NSUUID.UUID.UUIDString;sequence=failedWrites=evictedEvents=0;sessionStart=std::chrono::steady_clock::now();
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
    BWDiagnosticEvent(@"session.executable",executableIdentity());
    BWDiagnosticEvent(@"session.source",[NSString stringWithFormat:@"commit=%@ manifestSHA256=%@",[NSBundle.mainBundle objectForInfoDictionaryKey:@"BezWriteSourceRevision"]?:@"unknown",[NSBundle.mainBundle objectForInfoDictionaryKey:@"BezWriteSourceManifestSHA256"]?:@"unknown"]);
    BWDiagnosticEvent(@"session.limits",@"file=4MiB files=16 recentEvents=512 exportPayload=16MiB; installation method is not inferred from TIPA or UID");
    BWDiagnosticEvent(@"storage",logDirectory.path?:@"inherited app-owned log descriptor");
    if(storageFailure)BWDiagnosticEvent(@"storage.warning",storageFailure);
}

int BWDiagnosticsCreateHUDLog() {
    std::lock_guard lock(logMutex);
    int fd=createSession(@"hud",nullptr);
    if(fd<0)return -1;
    // Keep the source away from the readiness and diagnostic destination FDs.
    int source=fcntl(fd,F_DUPFD_CLOEXEC,200);const int duplicateError=errno;close(fd);
    if(source<0)storageFailure=[NSString stringWithFormat:@"duplicate HUD log: errno %d",duplicateError];
    return source;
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
            OSLogPosition* start=[store positionWithDate:[NSDate dateWithTimeIntervalSinceNow:-300]];
            NSPredicate* filter=[NSPredicate predicateWithFormat:@"subsystem CONTAINS[c] 'metal' OR composedMessage CONTAINS[c] 'metal' OR composedMessage CONTAINS[c] 'gpu' OR composedMessage CONTAINS[c] 'agx' OR composedMessage CONTAINS[c] 'sandbox' OR composedMessage CONTAINS[c] 'denied'"];
            OSLogEnumerator* entries=[store entriesEnumeratorWithOptions:0 position:start predicate:filter error:&error];
            if(!entries){BWDiagnosticEvent(@"system-log.unavailable",error.description?:@"enumerator returned nil");return;}
            NSUInteger count=0;
            for(OSLogEntry* entry in entries) {
                if(count>=512)break;
                ++count;
                BWDiagnosticEvent(@"system-log",[NSString stringWithFormat:@"%@ %@",entry.date,entry.composedMessage]);
            }
            BWDiagnosticEvent(@"system-log.end",[NSString stringWithFormat:@"current-process matching records=%lu (maximum 512; window 300 seconds; oldest matching records first)",static_cast<unsigned long>(count)]);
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
    add([NSString stringWithFormat:@"Counters: events=%llu failedWrites=%llu evictedMemoryEvents=%llu\n",static_cast<unsigned long long>(sequence),static_cast<unsigned long long>(failedWrites),static_cast<unsigned long long>(evictedEvents)]);
    NSUInteger remainingBudget=reportBudget;
    for(NSURL* url in [sessionLogs() reverseObjectEnumerator]) {
        NSNumber* size=nil;
        if(![url getResourceValue:&size forKey:NSURLFileSizeKey error:nil]){add([NSString stringWithFormat:@"Metadata unavailable: %@\n",url.lastPathComponent]);continue;}
        if(size.unsignedLongLongValue>bezwrite::diagnosticLogLimit||size.unsignedLongLongValue>remainingBudget){add([NSString stringWithFormat:@"Skipped %@: bytes=%@, file/export budget exceeded\n",url.lastPathComponent,size]);continue;}
        NSError* readError=nil;NSData* contents=[NSData dataWithContentsOfURL:url options:0 error:&readError];
        if(!contents){add([NSString stringWithFormat:@"\nUnreadable %@: %@\n",url.lastPathComponent,readError.description]);continue;}
        if(contents.length>bezwrite::diagnosticLogLimit||contents.length>remainingBudget){add([NSString stringWithFormat:@"Skipped growing log: %@\n",url.lastPathComponent]);continue;}
        remainingBudget-=contents.length;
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
    if(![text writeToURL:output atomically:YES encoding:NSUTF8StringEncoding error:error]){BWDiagnosticEvent(@"export.failed",@"Atomic diagnostic snapshot write failed");return nil;}
    BWDiagnosticEvent(@"export.saved",[NSString stringWithFormat:@"path=%@ characters=%lu",output.path,static_cast<unsigned long>(text.length)]);
    return output;
}
