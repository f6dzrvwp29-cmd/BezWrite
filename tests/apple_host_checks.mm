#import <Foundation/Foundation.h>
#include "MachReader.hpp"
#include "ProfileLoader.hpp"
#import "Diagnostics.h"
#include "AppearanceStore.hpp"
#include "StoragePaths.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <array>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
NSData* json(NSString* value){return [value dataUsingEncoding:NSUTF8StringEncoding];}
}
int main(int argc,char** argv) {
    @autoreleasepool {
        try {
            using namespace bezwrite;
            NSURL* diagnosticRoot=[[NSURL fileURLWithPath:NSTemporaryDirectory() isDirectory:YES] URLByAppendingPathComponent:NSUUID.UUID.UUIDString isDirectory:YES];
            BWDiagnosticsInitialize(@"app",diagnosticRoot,-1);
            BWDiagnosticEvent(@"test.marker",@"diagnostic event survives export");
            NSError* exportError=nil;NSURL* exported=BWDiagnosticsSnapshot(&exportError);
            require(exported&&!exportError,"diagnostics produce a shareable file");
            NSString* report=[NSString stringWithContentsOfURL:exported encoding:NSUTF8StringEncoding error:&exportError];
            require(report&&[report containsString:@"diagnostic event survives export"],"diagnostic export includes app events");
            // The HUD receives an already open app-owned file, independently of directory access.
            int childLog=BWDiagnosticsCreateHUDLog();require(childLog>=200,"child log source avoids reserved descriptors");
            const char marker[]="child diagnostic survives export\n";
            require(write(childLog,marker,sizeof(marker)-1)==sizeof(marker)-1,"inherited descriptor writes child diagnostics");close(childLog);
            exported=BWDiagnosticsSnapshot(&exportError);
            report=[NSString stringWithContentsOfURL:exported encoding:NSUTF8StringEncoding error:&exportError];
            require(report&&[report containsString:@"child diagnostic survives export"],"export includes independently written HUD log");
            for(int i=0;i<24;++i){int log=BWDiagnosticsCreateHUDLog();require(log>=0,"rotated child log opens");close(log);}
            NSArray* retained=[NSFileManager.defaultManager contentsOfDirectoryAtURL:[diagnosticRoot URLByAppendingPathComponent:@"BezWriteDiagnostics"] includingPropertiesForKeys:nil options:0 error:nil];
            require(retained.count==16,"diagnostics prune old sessions at the sixteen-file retention limit");
            exported=BWDiagnosticsSnapshot(&exportError);
            report=[NSString stringWithContentsOfURL:exported encoding:NSUTF8StringEncoding error:&exportError];
            require(report&&[report containsString:@"diagnostic event survives export"],"retention pruning preserves the active application log");
            require([report containsString:@"failedWrites="]&&[report containsString:@"session="]&&[report containsString:@"elapsed="],"export includes loss counters and session timing");
            [NSFileManager.defaultManager removeItemAtURL:diagnosticRoot error:nil];
            NSURL* appearanceRoot=[[NSURL fileURLWithPath:NSTemporaryDirectory() isDirectory:YES] URLByAppendingPathComponent:NSUUID.UUID.UUIDString isDirectory:YES];
            Appearance savedTheme;savedTheme.palette=3;savedTheme.mode=1;savedTheme.motion=1;savedTheme.ambient=false;
            NSError* appearanceError=nil;
            require(saveAppearance(savedTheme,appearanceRoot,&appearanceError),"appearance preferences persist to an app-owned file");
            auto loadedTheme=loadAppearance(appearanceRoot);
            require(loadedTheme.palette==3&&loadedTheme.mode==1&&loadedTheme.motion==2&&!loadedTheme.ambient,"expressive appearance survives a fresh read");
            [@"corrupt settings" writeToURL:[appearanceRoot URLByAppendingPathComponent:@"BezWrite.appearance"] atomically:YES encoding:NSUTF8StringEncoding error:nil];
            require(loadAppearance(appearanceRoot).palette==1,"corrupt appearance file restores safe defaults");
            require(writableDataDirectory(appearanceRoot,&appearanceError)!=nil,"selected storage directory passes an actual write probe");
            NSURL* blocked=[appearanceRoot URLByAppendingPathComponent:@"not-a-directory"];
            [@"existing file" writeToURL:blocked atomically:YES encoding:NSUTF8StringEncoding error:nil];
            require(!writableDataDirectory(blocked,&appearanceError)&&appearanceError,"an explicit invalid directory is reported instead of using an unrelated location");
            auto previousTheme=loadAppearance();
            require(saveAppearance(savedTheme,nil,&appearanceError),"standard user preferences save the theme without requiring Documents");
            require(loadAppearance().palette==3&&loadAppearance().mode==1,"theme loads from standard preferences");
            saveAppearance(previousTheme,nil,nullptr);
            BWDiagnosticEvent(@"test.memory-report",@"diagnostics do not depend on file export");
            require([BWDiagnosticsText() containsString:@"diagnostics do not depend on file export"],"in-memory report is available independently of export files");
            [NSFileManager.defaultManager removeItemAtURL:appearanceRoot error:nil];
            std::string reason;
            NSData* valid=json(@"{\"schema\":1,\"coordinates\":\"column-major-y-up-world-float32\",\"moduleUuid\":\"967C6E95-A58E-3802-ADB3-2CE1D85999C1\",\"moduleName\":\"UnityFramework\"}");
            auto profile=loadProfile(valid,reason);
            require(profile&&profile->moduleUuid&&profile->moduleName=="UnityFramework","Foundation profile parsing");
            require(!loadProfile(json(@"{\"schema\":true}"),reason),"boolean schema rejected");
            require(!loadProfile(json(@"not JSON"),reason),"malformed JSON rejected");
            require(!loadProfile([NSMutableData dataWithLength:1024*1024+1],reason),"oversized profile rejected");
            require(!loadProfile(json(@"{\"schema\":1,\"coordinates\":\"column-major-y-up-world-float32\",\"moduleUuid\":\"bad\"}"),reason),"invalid UUID rejected");
            std::array<std::uint64_t,3> source{0x1122334455667788ULL,0x8877665544332211ULL,42};
            const auto address=reinterpret_cast<Address>(source.data());
            MachReader memory;
            for(int i=0;i<16;++i) {
                require(memory.attachSelf(reason),"self task-port acquired");
                std::array<std::uint64_t,3> result{};
                require(memory.read(address,std::as_writable_bytes(std::span(result)))&&result==source,"Mach reads native process bytes");
                require(!memory.read(std::numeric_limits<Address>::max()-4,std::as_writable_bytes(std::span(result))),"overflowed native read rejected");
                require(argc>0&&memory.imageBase(std::filesystem::path(argv[0]).filename().string(),reason).has_value(),"dyld finds this executable");
                memory.detach();
                require(!memory.read(address,std::as_writable_bytes(std::span(result))),"detached reader refuses access");
            }
            require(!memory.attach(0,reason),"invalid external PID rejected");
            std::cout<<"PASS: Foundation profile parsing, malformed inputs; native Mach self-read, dyld lookup and repeated detach\n";
            return 0;
        }catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';return 1;}
    }
}

