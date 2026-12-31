// UIKit HUD hosting ABI follows Lessica/TrollSpeed (MIT), pinned in docs/HUD_HOST.md.
// Uses permissions granted by the installed jailbreak; no exploit or task-port fallback.
#import "HUDHost.h"
#import "BezWriteViewController.h"
#import "Diagnostics.h"
#include "GameProcess.hpp"
#include "AppStorage.hpp"
#include "StoragePaths.hpp"
#include "AppearanceStore.hpp"
#include "HUDReadiness.hpp"
#include "LaunchRetryGate.hpp"
#import <TargetConditionals.h>
#import <objc/message.h>
#import <objc/runtime.h>
#import <notify.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <csignal>
#include <cstdlib>
#include <execinfo.h>
#include <mach/mach.h>
#include <memory>
#include <atomic>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <string>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

static constexpr const char* stopNotification="dev.gotovoid.BezWrite.hud.stop";
static std::atomic<std::uint64_t> launchGeneration=0;
static bezwrite::LaunchRetryGate launchRetryGate;
void BWStopHUD(){++launchGeneration;BWDiagnosticEvent(@"hud.stop-request",@"");notify_post(stopNotification);}

#if TARGET_OS_SIMULATOR
void BWStartHUD(void (^completion)(BOOL,NSString*)){completion(NO,@"Системный HUD недоступен в симуляторе; требуется iPhone");}
int BWRunHUD(int,char**){return 1;}
#else
extern "C" char** environ;
extern "C" {
int posix_spawnattr_set_persona_np(const posix_spawnattr_t* __restrict,uid_t,uint32_t) __attribute__((weak_import));
int posix_spawnattr_set_persona_uid_np(const posix_spawnattr_t* __restrict,uid_t) __attribute__((weak_import));
int posix_spawnattr_set_persona_gid_np(const posix_spawnattr_t* __restrict,gid_t) __attribute__((weak_import));
int csops(pid_t,unsigned int,void*,size_t) __attribute__((weak_import));
int sandbox_check(pid_t,const char*,int,...) __attribute__((weak_import));
void GSInitialize(void) __attribute__((weak_import));
void GSEventInitialize(Boolean) __attribute__((weak_import));
void GSEventPushRunLoopMode(CFStringRef) __attribute__((weak_import));
void BKSDisplayServicesStart(void) __attribute__((weak_import));
void UIApplicationInitialize(void) __attribute__((weak_import));
void UIApplicationInstantiateSingleton(id) __attribute__((weak_import));
typedef struct __IOHIDEvent* IOHIDEventRef;
typedef struct __IOHIDService* IOHIDServiceRef;
typedef struct __IOHIDEventSystemClient* IOHIDEventSystemClientRef;
void* BKSHIDEventRegisterEventCallback(void (*)(void*,void*,IOHIDServiceRef,IOHIDEventRef)) __attribute__((weak_import));
IOHIDEventSystemClientRef IOHIDEventSystemClientCreate(CFAllocatorRef) __attribute__((weak_import));
IOHIDEventSystemClientRef IOHIDEventSystemClientCreateWithType(CFAllocatorRef,int,CFDictionaryRef) __attribute__((weak_import));
void IOHIDEventSystemClientScheduleWithRunLoop(IOHIDEventSystemClientRef,CFRunLoopRef,CFStringRef) __attribute__((weak_import));
void IOHIDEventSystemClientRegisterEventCallback(IOHIDEventSystemClientRef,void (*)(void*,void*,IOHIDServiceRef,IOHIDEventRef),void*,void*) __attribute__((weak_import));
uint32_t IOHIDEventGetType(IOHIDEventRef) __attribute__((weak_import));
CFArrayRef IOHIDEventGetChildren(IOHIDEventRef) __attribute__((weak_import));
CFIndex IOHIDEventGetIntegerValue(IOHIDEventRef,uint32_t) __attribute__((weak_import));
double IOHIDEventGetFloatValue(IOHIDEventRef,uint32_t) __attribute__((weak_import));
}
@interface UIApplication(BWHUDPrivate)
- (void)_accessibilityInit;
- (void)__completeAndRunAsPlugin;
@end
@interface UIWindow(BWHUDPrivate)
- (unsigned int)_contextId;
@end
@protocol BWDispatcher <NSObject>
- (void)_installEventRunLoopSources:(CFRunLoopRef)loop;
@end
@protocol BWHosting <NSObject>
- (void)registerWindowWithContextID:(unsigned int)context atLevel:(double)level;
@end
@protocol BWOrientation <NSObject>
- (long long)activeInterfaceOrientation;
- (void)setHandler:(id)handler;
- (void)invalidate;
@end
@protocol BWOrientationUpdate <NSObject>
- (long long)orientation;
@end
@protocol BWDisplayLayoutElement <NSObject>
- (NSString*)bundleIdentifier;
- (NSString*)identifier;
- (BOOL)isUIApplicationElement;
@end
@protocol BWDisplayLayout <NSObject>
- (NSArray*)elements;
@end
@protocol BWDisplayLayoutMonitorConfig <NSObject>
+ (instancetype)configurationForDefaultMainDisplayMonitor;
- (void)setTransitionHandler:(void (^)(id monitor,id layout,id context))handler;
@end
@protocol BWDisplayLayoutMonitor <NSObject>
+ (instancetype)monitorWithConfiguration:(id)configuration;
+ (instancetype)sharedMonitorForDisplayType:(long long)displayType;
- (id<BWDisplayLayout>)currentLayout;
- (void)invalidate;
@end
@protocol BWAXEvent <NSObject>
+ (instancetype)representationWithHIDEvent:(IOHIDEventRef)event hidStreamIdentifier:(NSString*)identifier;
- (BOOL)isTouchDown;
- (BOOL)isMove;
- (BOOL)isLift;
- (BOOL)isCancel;
- (CGPoint)location;
- (id)handInfo;
@end

static int readyDescriptor=-1;
static int crashLogFD=-1;
static std::atomic<const char*> hudStage{"init"};
static NSURL* dataDirectory;
static bool hostRegistered=false,hostFailed=false;
static BezWriteViewController* hudController;
static std::atomic<bool> targetVisible=false;
static Class eventClass;

static void writeCrashText(int fd,const char* text) {
    if(fd<0||!text)return;
    size_t len=0;while(text[len])++len;
    while(len){ssize_t n=write(fd,text,len);if(n<=0)break;text+=n;len-=size_t(n);}
}
static void writeCrashHex(int fd,uintptr_t value) {
    char buffer[20];buffer[0]='0';buffer[1]='x';
    static constexpr char digits[]="0123456789abcdef";
    for(int i=0;i<16;++i)buffer[2+i]=digits[(value>>((15-i)*4))&0xf];
    buffer[18]=0;writeCrashText(fd,buffer);
}
static void writeCrashInt(int fd,int value) {
    char buffer[16];int pos=0;unsigned int mag=0;
    if(value<0){buffer[pos++]='-';mag=unsigned(-(value+1))+1u;}else mag=unsigned(value);
    char rev[16];int r=0;do{rev[r++]=char('0'+(mag%10u));mag/=10u;}while(mag);
    while(r)buffer[pos++]=rev[--r];
    buffer[pos]=0;writeCrashText(fd,buffer);
}
static void hudCrashHandler(int sig,siginfo_t* info,void*) {
    const int fd=crashLogFD;
    if(fd>=0) {
        writeCrashText(fd,"\n[hud.crash] signal=");writeCrashInt(fd,sig);
        if(info){writeCrashText(fd," code=");writeCrashInt(fd,info->si_code);writeCrashText(fd," addr=");writeCrashHex(fd,reinterpret_cast<uintptr_t>(info->si_addr));}
        const char* stage=hudStage.load(std::memory_order_relaxed);
        writeCrashText(fd," stage=");writeCrashText(fd,stage?stage:"unknown");writeCrashText(fd,"\n");
        void* frames[32];int count=backtrace(frames,32);
        if(count>0)backtrace_symbols_fd(frames,count,fd);
        writeCrashText(fd,"[hud.crash.end]\n");
    }
    signal(sig,SIG_DFL);raise(sig);
}
static void installHUDCrashHandlers() {
    struct sigaction action{};action.sa_sigaction=hudCrashHandler;sigemptyset(&action.sa_mask);action.sa_flags=SA_SIGINFO|SA_RESETHAND;
    for(int sig:{SIGSEGV,SIGBUS,SIGABRT,SIGILL,SIGTRAP})sigaction(sig,&action,nullptr);
}
static void reportReady(NSString* error) {
    if(readyDescriptor<0)return;
    BWDiagnosticEvent(error?@"hud.failed":@"hud.ready",error?:@"Ready acknowledgement");
    hostRegistered=error==nil;hostFailed=error!=nil;
    NSString* line=error?[@"ERROR:" stringByAppendingString:[error stringByReplacingOccurrencesOfString:@"\n" withString:@" "]]:@"READY";
    NSData* bytes=[[line stringByAppendingString:@"\n"] dataUsingEncoding:NSUTF8StringEncoding];
    const auto* p=static_cast<const char*>(bytes.bytes);size_t left=MIN(bytes.length,2048u);
    while(left){ssize_t n=write(readyDescriptor,p,left);if(n<0&&errno==EINTR)continue;if(n<=0)break;p+=n;left-=n;}
    close(readyDescriptor);readyDescriptor=-1;
    // Send the readiness error before collecting logs, so collection cannot delay it.
    if(error)BWDiagnosticsCaptureSystemLog();
}

void BWStartHUD(void (^completion)(BOOL,NSString*)) {
    const auto retryAfter=launchRetryGate.remaining().count();
    if(retryAfter>0) {
        NSString* message=[NSString stringWithFormat:@"ОС отклонила предыдущий запуск HUD. Повторная попытка доступна через %lld с. Это пауза между попытками, а не устранение отказа ОС.",static_cast<long long>(retryAfter)];
        BWDiagnosticEvent(@"hud.retry-delayed",message);completion(NO,message);return;
    }
    BWDiagnosticEvent(@"hud.start-request",[NSString stringWithFormat:@"identity=root-persona uid=%u euid=%u gid=%u egid=%u",unsigned(getuid()),unsigned(geteuid()),unsigned(getgid()),unsigned(getegid())]);
    uint32_t csFlags=0;
    const int csResult=csops?csops(getpid(),0,&csFlags,sizeof(csFlags)):-1;
    const int sbExec=sandbox_check?sandbox_check(getpid(),"process-exec",1|int(0x80000000),NSBundle.mainBundle.executablePath.fileSystemRepresentation):-2;
    BWDiagnosticEvent(@"hud.runtime-policy",[NSString stringWithFormat:@"csops=%d csFlags=0x%x sandboxProcessExec=%d personaAPI=%d",csResult,csFlags,sbExec,(posix_spawnattr_set_persona_np&&posix_spawnattr_set_persona_uid_np&&posix_spawnattr_set_persona_gid_np)?1:0]);
    NSError* storageError=nil;
    NSURL* documents=bezwrite::writableDataDirectory(nil,&storageError);
    NSString* executable=NSBundle.mainBundle.executablePath;
    if(!documents||!executable){NSString* reason=storageError.localizedDescription?:@"Не удалось определить пути приложения";BWDiagnosticEvent(@"hud.storage-failed",reason);completion(NO,reason);return;}
    std::error_code directoryError;
    if(!bezwrite::prepareDataDirectory(documents.path.fileSystemRepresentation,directoryError)) {
        NSString* message=[NSString stringWithFormat:@"Не удалось подготовить каталог HUD: %s (%d)",directoryError.message().c_str(),directoryError.value()];
        BWDiagnosticEvent(@"hud.directory-failed",[@[documents.path?:@"unknown",message] componentsJoinedByString:@": "]);completion(NO,message);return;
    }
    BWDiagnosticEvent(@"hud.directory",documents.path);
    NSError* metadataError=nil;
    NSDictionary* executableInfo=[NSFileManager.defaultManager attributesOfItemAtPath:executable error:&metadataError];
    const int accessResult=access(executable.fileSystemRepresentation,X_OK);
    const int accessError=accessResult==0?0:errno;
    BWDiagnosticEvent(@"hud.executable",[NSString stringWithFormat:@"path=%@ bytes=%@ permissions=%#lo accessXOK=%d errno=%d (%s) metadataError=%@; access is advisory and does not establish spawn authorization",executable,executableInfo[NSFileSize],static_cast<unsigned long>([executableInfo[NSFilePosixPermissions] unsignedLongValue]),accessResult,accessError,strerror(accessError),metadataError.description?:@"none"]);
    BWStopHUD();const auto generation=launchGeneration.load();
    NSString* launchStop=[@"dev.gotovoid.BezWrite.hud.launch." stringByAppendingString:NSUUID.UUID.UUIDString];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
        if(launchGeneration!=generation){dispatch_async(dispatch_get_main_queue(),^{completion(NO,@"Запуск HUD отменён");});return;}
        int descriptors[2];
        if(pipe(descriptors)!=0){BWDiagnosticEvent(@"hud.pipe-failed",[NSString stringWithFormat:@"errno=%d",errno]);dispatch_async(dispatch_get_main_queue(),^{completion(NO,@"Не удалось создать канал готовности HUD");});return;}
        for(int index=0;index<2;++index) {
            if(fcntl(descriptors[index],F_SETFD,FD_CLOEXEC)<0) {
                const int code=errno;
                NSString* message=[NSString stringWithFormat:@"Не удалось настроить канал HUD [stage=pipe-cloexec-%d code=%d]: %s",index,code,strerror(code)];
                close(descriptors[0]);close(descriptors[1]);BWDiagnosticEvent(@"hud.pipe-failed",message);
                dispatch_async(dispatch_get_main_queue(),^{completion(NO,message);});return;
            }
        }
        posix_spawnattr_t attributes;posix_spawn_file_actions_t actions;
        // These APIs return the error directly; errno may belong to another call.
        // Preserve the first failing operation rather than calling every failure
        // a posix_spawn rejection. This does not change launch permissions.
        const char* failedStage=nullptr;
        auto recordStep=[&](const char* stage,int result){
            BWDiagnosticEvent(@"hud.launch-step",[NSString stringWithFormat:@"stage=%s code=%d",stage,result]);
            if(result&&!failedStage)failedStage=stage;
            return result;
        };
        auto failureMessage=[&](int result){
            NSString* message=[NSString stringWithFormat:@"Не удалось запустить HUD [stage=%s code=%d]: %s",failedStage?failedStage:"unknown",result,strerror(result)];
            if(result==EPERM&&failedStage&&std::strcmp(failedStage,"posix_spawn")==0)
                message=[message stringByAppendingString:@". ОС отклонила создание процесса HUD; готовность HUD не подтверждена. По EPERM нельзя определить, связан ли отказ с sandbox, подписью или политикой запуска. Для проверки нужны способ установки приложения и системные сообщения устройства за время запуска."];
            BWDiagnosticEvent(@"hud.launch-failed",message);
            return message;
        };
        auto configureAttributes=[&](posix_spawnattr_t& target,bool useRootPersona)->int {
            int stepError=recordStep(useRootPersona?"root.posix_spawnattr_init":"fallback.posix_spawnattr_init",posix_spawnattr_init(&target));
            if(stepError)return stepError;
            stepError=recordStep(useRootPersona?"root.posix_spawnattr_setpgroup":"fallback.posix_spawnattr_setpgroup",posix_spawnattr_setpgroup(&target,0));
            short flags=POSIX_SPAWN_SETPGROUP;
#ifdef POSIX_SPAWN_CLOEXEC_DEFAULT
            flags|=POSIX_SPAWN_CLOEXEC_DEFAULT;
#endif
            if(!stepError)stepError=recordStep(useRootPersona?"root.posix_spawnattr_setflags":"fallback.posix_spawnattr_setflags",posix_spawnattr_setflags(&target,flags));
            if(!stepError&&useRootPersona) {
                constexpr uid_t rootPersonaID=99;
                constexpr uint32_t personaOverrideFlag=1;
                if(posix_spawnattr_set_persona_np&&posix_spawnattr_set_persona_uid_np&&posix_spawnattr_set_persona_gid_np) {
                    stepError=recordStep("root.persona_set",posix_spawnattr_set_persona_np(&target,rootPersonaID,personaOverrideFlag));
                    if(!stepError)stepError=recordStep("root.persona_uid",posix_spawnattr_set_persona_uid_np(&target,0));
                    if(!stepError)stepError=recordStep("root.persona_gid",posix_spawnattr_set_persona_gid_np(&target,0));
                }else {
                    stepError=recordStep("root.persona_api_missing",ENOTSUP);
                }
            }
            if(stepError)posix_spawnattr_destroy(&target);
            return stepError;
        };
        int error=recordStep("posix_spawn_file_actions_init",posix_spawn_file_actions_init(&actions));
        if(error){NSString* message=failureMessage(error);close(descriptors[0]);close(descriptors[1]);dispatch_async(dispatch_get_main_queue(),^{completion(NO,message);});return;}
        if(!error)error=recordStep("close-read-pipe",posix_spawn_file_actions_addclose(&actions,descriptors[0]));
        if(!error)error=recordStep("dup-ready-pipe",posix_spawn_file_actions_adddup2(&actions,descriptors[1],198));
        if(!error&&descriptors[1]!=198)error=recordStep("close-write-pipe",posix_spawn_file_actions_addclose(&actions,descriptors[1]));
        int diagnosticFD=BWDiagnosticsCreateHUDLog();
        if(diagnosticFD>=0&&!error)error=recordStep("dup-diagnostic-log",posix_spawn_file_actions_adddup2(&actions,diagnosticFD,199));
        if(diagnosticFD<0)BWDiagnosticEvent(@"hud.log-unavailable",@"Child log could not be opened; readiness errors will still be recorded");
        const char* arguments[]={executable.fileSystemRepresentation,"--bezwrite-hud",documents.path.fileSystemRepresentation,"198",launchStop.UTF8String,nullptr};
        std::vector<std::string> environment;
        for(char** item=environ;item&&*item;++item)if(!std::string_view(*item).starts_with("BEZWRITE_APPEARANCE="))environment.emplace_back(*item);
        environment.push_back("BEZWRITE_APPEARANCE="+bezwrite::serializeAppearance(bezwrite::loadAppearance()));
        std::vector<char*> environmentPointers;for(auto& item:environment)environmentPointers.push_back(item.data());environmentPointers.push_back(nullptr);
        pid_t child=0;
        if(!error&&launchGeneration!=generation)error=recordStep("launch-cancelled",ECANCELED);
        bool spawnedAsRoot=false;
        if(!error) {
            int rootError=configureAttributes(attributes,true);
            if(!rootError) {
                rootError=recordStep("posix_spawn",posix_spawn(&child,arguments[0],&actions,&attributes,const_cast<char**>(arguments),environmentPointers.data()));
                posix_spawnattr_destroy(&attributes);
            }
            if(!rootError) {
                spawnedAsRoot=true;
                error=0;
            }else {
                BWDiagnosticEvent(@"hud.root-spawn-fallback",[NSString stringWithFormat:@"Root persona spawn returned %d (%s); retrying with inherited identity",rootError,strerror(rootError)]);
                failedStage=nullptr;
                int fallbackError=configureAttributes(attributes,false);
                if(!fallbackError) {
                    fallbackError=recordStep("posix_spawn",posix_spawn(&child,arguments[0],&actions,&attributes,const_cast<char**>(arguments),environmentPointers.data()));
                    posix_spawnattr_destroy(&attributes);
                }
                error=fallbackError;
            }
            launchRetryGate.recordResult(error);
        }
        if(diagnosticFD>=0)close(diagnosticFD);
        posix_spawn_file_actions_destroy(&actions);close(descriptors[1]);
        if(error){close(descriptors[0]);NSString* message=failureMessage(error);dispatch_async(dispatch_get_main_queue(),^{completion(NO,message);});return;}
        BWDiagnosticEvent(@"hud.spawned",[NSString stringWithFormat:@"pid=%d rootPersona=%d",child,spawnedAsRoot?1:0]);
        auto childExited=std::make_shared<std::atomic<bool>>(false);
        auto childExitStatus=std::make_shared<std::atomic<int>>(0);
        dispatch_semaphore_t exitSignal=dispatch_semaphore_create(0);
        dispatch_source_t reaper=dispatch_source_create(DISPATCH_SOURCE_TYPE_PROC,child,DISPATCH_PROC_EXIT,dispatch_get_global_queue(QOS_CLASS_UTILITY,0));
        if(reaper){dispatch_source_set_event_handler(reaper,^{int status=0;pid_t result;do{result=waitpid(child,&status,0);}while(result<0&&errno==EINTR);childExitStatus->store(status);childExited->store(true);dispatch_semaphore_signal(exitSignal);BWDiagnosticEvent(@"hud.exited",[NSString stringWithFormat:@"pid=%d waitpid=%d status=%d",child,result,status]);dispatch_source_cancel(reaper);});dispatch_resume(reaper);}
        const auto waitStart=std::chrono::steady_clock::now();
        auto answer=bezwrite::readHUDReply(descriptors[0],std::chrono::seconds(10),launchGeneration,generation);
        const auto waitElapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-waitStart);
        close(descriptors[0]);BOOL ready=answer=="READY\n"&&launchGeneration==generation;
        NSString* message=nil;
        if(launchGeneration!=generation) {
            message=@"Запуск HUD отменён";
        }else if(ready) {
            message=@"HUD готов; ожидаем игру";
        }else if(answer.starts_with("ERROR:")) {
            message=[[NSString stringWithUTF8String:answer.substr(6).c_str()] stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]?:@"Ошибка запуска HUD";
        }else {
            if(!childExited->load()&&waitElapsed<std::chrono::seconds(9))
                dispatch_semaphore_wait(exitSignal,dispatch_time(DISPATCH_TIME_NOW,300*NSEC_PER_MSEC));
            if(childExited->load()) {
                const int st=childExitStatus->load();
                if(WIFSIGNALED(st)) {
                    const int sig=WTERMSIG(st);
                    const char* sigName=strsignal(sig);
                    message=[NSString stringWithFormat:@"Процесс HUD завершился по сигналу %d (%s) до подтверждения готовности. Экспортируйте диагностику.",sig,sigName?sigName:"unknown"];
                }else if(WIFEXITED(st)) {
                    message=[NSString stringWithFormat:@"Процесс HUD завершился с кодом %d до подтверждения готовности. Экспортируйте диагностику.",WEXITSTATUS(st)];
                }else {
                    message=[NSString stringWithFormat:@"Процесс HUD завершился (status=%d) до подтверждения готовности. Экспортируйте диагностику.",st];
                }
            }else {
                message=@"HUD не подтвердил готовность за 10 секунд. Экспортируйте диагностику: нужны этап запуска, ответ readiness и статус дочернего процесса.";
            }
        }
        if(!ready)notify_post(launchStop.UTF8String);
        BWDiagnosticEvent(@"hud.acknowledgement",message);
        dispatch_async(dispatch_get_main_queue(),^{completion(ready,message);});
    });
}

@interface BWDaemonApplication:UIApplication
@end
@implementation BWDaemonApplication
- (instancetype)init {
    if((self=[super init])) {
        hudStage.store("daemon.app.init",std::memory_order_relaxed);
        @try {
            id dispatcher=[self valueForKey:@"eventDispatcher"];
            bool installedLegacyDispatcher=false;
            if(dispatcher) {
                if([dispatcher respondsToSelector:@selector(_installEventRunLoopSources:)]) {
                    [(id<BWDispatcher>)dispatcher _installEventRunLoopSources:CFRunLoopGetMain()];
                    installedLegacyDispatcher=true;
                    BWDiagnosticEvent(@"hud.dispatcher",@"Installed event run loop sources via _installEventRunLoopSources:");
                }else {
                    BWDiagnosticEvent(@"hud.dispatcher",[NSString stringWithFormat:@"iOS 16+/17+ UIKit compat: %@ has no _installEventRunLoopSources:; skipping UIEventFetcher override and using HID callback path",NSStringFromClass([dispatcher class])]);
                }
            }else {
                BWDiagnosticEvent(@"hud.dispatcher",@"eventDispatcher is nil; continuing with HID callback path");
            }
            if(installedLegacyDispatcher) {
                Class fetcherClass=NSClassFromString(@"UIEventFetcher");
                if(fetcherClass) {
                    id fetcher=[[fetcherClass alloc]init];
                    @try {[dispatcher setValue:fetcher forKey:@"eventFetcher"];}@catch(NSException* e){BWDiagnosticEvent(@"hud.dispatcher-warn",e.reason?:@"dispatcher.eventFetcher failed");}
                    SEL setSink=NSSelectorFromString(@"setEventFetcherSink:");
                    if([fetcher respondsToSelector:setSink]) {
                        ((void(*)(id,SEL,id))objc_msgSend)(fetcher,setSink,dispatcher);
                    }else {
                        @try {[fetcher setValue:dispatcher forKey:@"eventFetcherSink"];}@catch(NSException* e){BWDiagnosticEvent(@"hud.dispatcher-warn",e.reason?:@"fetcher.eventFetcherSink failed");}
                    }
                    @try {[self setValue:fetcher forKey:@"eventFetcher"];}@catch(NSException* e){BWDiagnosticEvent(@"hud.dispatcher-warn",e.reason?:@"app.eventFetcher failed");}
                }
            }
        }@catch(NSException* exception){
            BWDiagnosticEvent(@"hud.dispatcher-exception",exception.reason?:@"UIKit exception");
        }
    }
    return self;
}
@end

@interface BWDaemonWindow:UIWindow
@property(nonatomic)BOOL buttonWindow;
@end
@implementation BWDaemonWindow
+ (BOOL)_isSystemWindow{return YES;}
- (BOOL)_isWindowServerHostingManaged{return NO;}
- (BOOL)_isSecure{return YES;}
- (BOOL)_shouldCreateContextAsSecure{return YES;}
- (BOOL)_ignoresHitTest{return !self.buttonWindow&&!hudController.isMenuVisible;}
@end

static UIColor* bwRGB(std::uint32_t hex,CGFloat alpha) {
    return [UIColor colorWithRed:((hex>>16)&0xff)/255.0 green:((hex>>8)&0xff)/255.0 blue:(hex&0xff)/255.0 alpha:alpha];
}

@interface BWPillViewController:UIViewController
@property(nonatomic,copy)void (^onToggle)(void);
@property(nonatomic)BOOL userMoved;
- (void)applyPalette:(bezwrite::AppearancePalette)palette active:(BOOL)active;
- (void)applyOrientationAngle:(CGFloat)angle;
- (void)pressDown;
- (void)pressUp;
@end
@implementation BWPillViewController {
    UIControl* _pill;
    UIView* _dot;
    UILabel* _label;
    bezwrite::AppearancePalette _palette;
    BOOL _active;
    CGPoint _panStartCenter;
}
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor=UIColor.clearColor;
    _pill=[[UIControl alloc]initWithFrame:CGRectMake(0,0,116,34)];
    _pill.layer.cornerRadius=17.0;
    if(@available(iOS 13.0,*))_pill.layer.cornerCurve=kCACornerCurveContinuous;
    _pill.layer.borderWidth=1.2;
    _pill.layer.shadowOffset=CGSizeMake(0,3);
    _pill.layer.shadowRadius=8.0;
    _pill.layer.shadowOpacity=0.35f;
    _pill.translatesAutoresizingMaskIntoConstraints=NO;
    [_pill addTarget:self action:@selector(pressDown) forControlEvents:UIControlEventTouchDown];
    [_pill addTarget:self action:@selector(pressUp) forControlEvents:UIControlEventTouchUpOutside|UIControlEventTouchCancel];
    [_pill addTarget:self action:@selector(tapped) forControlEvents:UIControlEventTouchUpInside];

    _dot=[[UIView alloc]initWithFrame:CGRectMake(12,13,8,8)];
    _dot.layer.cornerRadius=4.0;
    _dot.userInteractionEnabled=NO;
    [_pill addSubview:_dot];

    _label=[[UILabel alloc]initWithFrame:CGRectMake(26,0,82,34)];
    _label.text=@"BezWrite";
    _label.textAlignment=NSTextAlignmentLeft;
    _label.userInteractionEnabled=NO;
    UIFontDescriptor* base=[UIFont systemFontOfSize:13.5 weight:UIFontWeightSemibold].fontDescriptor;
    UIFontDescriptor* rounded=[base fontDescriptorWithDesign:UIFontDescriptorSystemDesignRounded];
    _label.font=rounded?[UIFont fontWithDescriptor:rounded size:13.5]:[UIFont systemFontOfSize:13.5 weight:UIFontWeightSemibold];
    [_pill addSubview:_label];

    [self.view addSubview:_pill];
    [NSLayoutConstraint activateConstraints:@[
        [_pill.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],
        [_pill.centerYAnchor constraintEqualToAnchor:self.view.centerYAnchor],
        [_pill.widthAnchor constraintEqualToConstant:116],
        [_pill.heightAnchor constraintEqualToConstant:34]
    ]];

    UIPanGestureRecognizer* pan=[[UIPanGestureRecognizer alloc]initWithTarget:self action:@selector(handlePan:)];
    [_pill addGestureRecognizer:pan];
    _palette=bezwrite::appearancePalette(bezwrite::loadAppearance(dataDirectory),false);
    [self applyPalette:_palette active:NO];
}
- (void)applyPalette:(bezwrite::AppearancePalette)palette active:(BOOL)active {
    _palette=palette;_active=active;
    UIColor* accent=bwRGB(palette.accent,1.0);
    if(active) {
        _pill.backgroundColor=bwRGB(palette.accent,palette.light?0.94:0.28);
        _pill.layer.borderColor=accent.CGColor;
        _dot.backgroundColor=palette.light?bwRGB(palette.onAccent,1.0):accent;
        _label.textColor=palette.light?bwRGB(palette.onAccent,1.0):bwRGB(palette.text,1.0);
    }else {
        _pill.backgroundColor=palette.light?bwRGB(palette.surface,0.92):bwRGB(palette.elevated,0.90);
        _pill.layer.borderColor=bwRGB(palette.accent,0.55).CGColor;
        _dot.backgroundColor=accent;
        _label.textColor=bwRGB(palette.text,1.0);
    }
    _pill.layer.shadowColor=accent.CGColor;
}
- (void)applyOrientationAngle:(CGFloat)angle {
    self.view.transform=CGAffineTransformMakeRotation(angle);
}
- (void)pressDown {
    [UIView animateWithDuration:0.14 delay:0 usingSpringWithDamping:0.65 initialSpringVelocity:0.4 options:UIViewAnimationOptionAllowUserInteraction animations:^{
        self->_pill.transform=CGAffineTransformMakeScale(0.93,0.93);
    } completion:nil];
}
- (void)pressUp {
    [UIView animateWithDuration:0.24 delay:0 usingSpringWithDamping:0.6 initialSpringVelocity:0.6 options:UIViewAnimationOptionAllowUserInteraction animations:^{
        self->_pill.transform=CGAffineTransformIdentity;
    } completion:nil];
}
- (void)tapped {
    [self pressUp];
    if(self.onToggle)self.onToggle();
}
- (void)handlePan:(UIPanGestureRecognizer*)pan {
    UIWindow* win=self.view.window;
    if(!win)return;
    if(pan.state==UIGestureRecognizerStateBegan) {
        _panStartCenter=win.center;
    }else if(pan.state==UIGestureRecognizerStateChanged) {
        CGPoint t=[pan translationInView:nil];
        CGRect bounds=UIScreen.mainScreen.bounds;
        CGFloat hw=win.bounds.size.width*0.5+8.0,hh=win.bounds.size.height*0.5+8.0;
        CGFloat nx=std::clamp(_panStartCenter.x+t.x,hw,bounds.size.width-hw);
        CGFloat ny=std::clamp(_panStartCenter.y+t.y,hh,bounds.size.height-hh);
        win.center=CGPointMake(nx,ny);
        self.userMoved=YES;
    }
}
@end

@interface BWDaemonDelegate:UIResponder<UIApplicationDelegate>
@property(nonatomic,strong)BWDaemonWindow* window;
- (void)handleHIDPoint:(CGPoint)point phase:(UITouchPhase)phase;
@end
static BWDaemonDelegate* activeDaemonDelegate=nil;
static UITextField* bwAttachSecureContainer(UIWindow* window,UIView* contentView) {
    if(!window||!contentView)return nil;
    @try {
        UITextField* field=[[UITextField alloc]initWithFrame:window.bounds];
        field.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
        field.backgroundColor=UIColor.clearColor;
        field.userInteractionEnabled=NO;
        field.secureTextEntry=NO;
        [window addSubview:field];
        UIView* canvas=field.subviews.firstObject;
        if(!canvas){[field removeFromSuperview];return nil;}
        canvas.frame=field.bounds;
        canvas.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
        canvas.userInteractionEnabled=YES;
        [canvas addSubview:contentView];
        contentView.frame=canvas.bounds;
        return field;
    }@catch(NSException* e){
        BWDiagnosticEvent(@"hud.secure-container-error",e.reason?:@"secure container failed");
        return nil;
    }
}
@implementation BWDaemonDelegate {
    BWDaemonWindow* _button;
    BWPillViewController* _pillController;
    UITextField* _mainSecureField;
    UITextField* _pillSecureField;
    BOOL _lastHideFromCapture;
    id<BWHosting> _hosting;
    id<BWOrientation> _orientation;
    id<BWDisplayLayoutMonitor> _layoutMonitor;
    dispatch_source_t _timer;
    std::atomic<bool> _layoutObserved;
    std::atomic<bool> _layoutTargetActive;
    UIInterfaceOrientation _lastOrientation;
    BOOL _lastActive;
    BOOL _sawGameProcess;
    int _gameMissingTicks;
    BOOL _pillTouchActive;
    BOOL _pillDragging;
    CGPoint _pillTouchStart;
    CGPoint _pillStartCenter;
}
- (void)handleHIDPoint:(CGPoint)point phase:(UITouchPhase)phase {
    if(!targetVisible.load()||!_button)return;
    CGRect pillHit=CGRectInset(_button.frame,-8.0,-8.0);
    if(phase==UITouchPhaseBegan) {
        if(CGRectContainsPoint(pillHit,point)) {
            _pillTouchActive=YES;_pillDragging=NO;
            _pillTouchStart=point;_pillStartCenter=_button.center;
            [_pillController pressDown];
            return;
        }
        _pillTouchActive=NO;
    }else if(_pillTouchActive) {
        if(phase==UITouchPhaseMoved) {
            CGFloat dx=point.x-_pillTouchStart.x,dy=point.y-_pillTouchStart.y;
            if(!_pillDragging&&(dx*dx+dy*dy)>100.0)_pillDragging=YES;
            if(_pillDragging) {
                CGRect bounds=UIScreen.mainScreen.bounds;
                CGFloat hw=_button.bounds.size.width*0.5+8.0,hh=_button.bounds.size.height*0.5+8.0;
                CGFloat nx=std::clamp(_pillStartCenter.x+dx,hw,bounds.size.width-hw);
                CGFloat ny=std::clamp(_pillStartCenter.y+dy,hh,bounds.size.height-hh);
                _button.center=CGPointMake(nx,ny);
                _pillController.userMoved=YES;
            }
            return;
        }
        if(phase==UITouchPhaseEnded||phase==UITouchPhaseCancelled) {
            BOOL wasDragging=_pillDragging;
            _pillTouchActive=NO;_pillDragging=NO;
            [_pillController pressUp];
            if(phase==UITouchPhaseEnded&&!wasDragging&&_pillController.onToggle)_pillController.onToggle();
            return;
        }
    }
    if(hudController.isMenuVisible) {
        [hudController handleHostTouchAtScreenPoint:point phase:phase];
    }
}
- (void)updateLayout:(id<BWDisplayLayout>)layout {
    if(!layout)return;
    @try {
        NSArray* elements=[layout respondsToSelector:@selector(elements)]?[layout elements]:nil;
        if(!elements)return;
        bool foundTarget=false;
        for(id item in elements) {
            NSString* bid=[item respondsToSelector:@selector(bundleIdentifier)]?[(id<BWDisplayLayoutElement>)item bundleIdentifier]:nil;
            NSString* ident=[item respondsToSelector:@selector(identifier)]?[(id<BWDisplayLayoutElement>)item identifier]:nil;
            if([bid isEqualToString:@"com.axlebolt.standoff2"]||[ident isEqualToString:@"com.axlebolt.standoff2"]){foundTarget=true;break;}
        }
        _layoutObserved.store(true);
        _layoutTargetActive.store(foundTarget);
    }@catch(NSException* e){
        BWDiagnosticEvent(@"hud.layout-exception",e.reason?:@"layout inspect failed");
    }
}
- (BOOL)isTargetForeground {
    if(_layoutMonitor&&[_layoutMonitor respondsToSelector:@selector(currentLayout)]) {
        [self updateLayout:[_layoutMonitor currentLayout]];
    }
    if(_layoutObserved.load())return _layoutTargetActive.load()?YES:NO;
    std::string reason;
    return bezwrite::findGameProcess(reason)>0?YES:NO;
}
- (BOOL)registerHostedWindow:(UIWindow*)window label:(NSString*)label {
    hudStage.store("delegate.context_id",std::memory_order_relaxed);
    if(![window respondsToSelector:@selector(_contextId)]){
        reportReady(@"UIWindow не поддерживает _contextId");return NO;
    }
    unsigned int context=window._contextId;
    double level=double(window.windowLevel);
    BWDiagnosticEvent(@"hud.register-window",[NSString stringWithFormat:@"label=%@ contextId=%u level=%.1f",label,context,level]);
    if(!context){reportReady(@"Не создан графический контекст HUD");return NO;}
    hudStage.store("delegate.register_window",std::memory_order_relaxed);
    SEL sel=@selector(registerWindowWithContextID:atLevel:);
    NSMethodSignature* sig=[(NSObject*)_hosting methodSignatureForSelector:sel];
    if(sig&&sig.numberOfArguments>=4) {
        NSInvocation* inv=[NSInvocation invocationWithMethodSignature:sig];
        [inv setSelector:sel];[inv setTarget:_hosting];
        [inv setArgument:&context atIndex:2];[inv setArgument:&level atIndex:3];
        [inv invoke];
    }else {
        [_hosting registerWindowWithContextID:context atLevel:level];
    }
    return YES;
}
- (void)tick {
    hudStage.store("delegate.tick",std::memory_order_relaxed);
    std::string procReason;
    const int gamePid=bezwrite::findGameProcess(procReason);
    if(gamePid>0) {
        _sawGameProcess=YES;
        _gameMissingTicks=0;
    }else if(_sawGameProcess) {
        if(++_gameMissingTicks>=4) {
            BWDiagnosticEvent(@"hud.auto-unload",@"Standoff 2 closed; unloading HUD");
            targetVisible=false;
            [hudController shutdownHost];
            CFRunLoopStop(CFRunLoopGetMain());
            return;
        }
    }
    BOOL active=[self isTargetForeground];
    targetVisible=active;[hudController setHostTargetActive:active];
    self.window.hidden=!active;_button.hidden=!active;
    const BOOL hideCapture=hudController.hideFromCapture;
    if(hideCapture!=_lastHideFromCapture) {
        _lastHideFromCapture=hideCapture;
        if(_mainSecureField)_mainSecureField.secureTextEntry=hideCapture;
        if(_pillSecureField)_pillSecureField.secureTextEntry=hideCapture;
        BWDiagnosticEvent(@"hud.capture-protection",hideCapture?@"enabled":@"disabled");
    }
    if(active) {
        long long value=(_orientation&&[_orientation respondsToSelector:@selector(activeInterfaceOrientation)])?[_orientation activeInterfaceOrientation]:1;
        UIInterfaceOrientation orientation=value>=1&&value<=4?UIInterfaceOrientation(value):UIInterfaceOrientationPortrait;
        if(!_lastActive||orientation!=_lastOrientation) {
            CGRect screen=UIScreen.mainScreen.bounds;CGSize size=screen.size;
            CGFloat angle=0;
            if(orientation==UIInterfaceOrientationLandscapeLeft){angle=-M_PI_2;size=CGSizeMake(size.height,size.width);}
            else if(orientation==UIInterfaceOrientationLandscapeRight){angle=M_PI_2;size=CGSizeMake(size.height,size.width);}
            else if(orientation==UIInterfaceOrientationPortraitUpsideDown)angle=M_PI;
            hudController.view.bounds=(CGRect){CGPointZero,size};hudController.view.center=CGPointMake(CGRectGetMidX(screen),CGRectGetMidY(screen));
            hudController.view.transform=CGAffineTransformMakeRotation(angle);[hudController.view layoutIfNeeded];
            [_pillController applyOrientationAngle:angle];
            if(!_pillController.userMoved) {
                const bool landscape=(orientation==UIInterfaceOrientationLandscapeLeft||orientation==UIInterfaceOrientationLandscapeRight);
                const CGFloat w=landscape?40.0:124.0,h=landscape?124.0:40.0;
                CGFloat cx=CGRectGetMidX(screen),cy=68.0;
                if(orientation==UIInterfaceOrientationLandscapeLeft){cx=screen.size.width-28.0;cy=CGRectGetMidY(screen);}
                else if(orientation==UIInterfaceOrientationLandscapeRight){cx=28.0;cy=CGRectGetMidY(screen);}
                else if(orientation==UIInterfaceOrientationPortraitUpsideDown){cx=CGRectGetMidX(screen);cy=screen.size.height-68.0;}
                _button.bounds=CGRectMake(0,0,w,h);
                _button.center=CGPointMake(cx,cy);
            }
            _lastOrientation=orientation;
        }
        [_pillController applyPalette:bezwrite::appearancePalette(bezwrite::loadAppearance(dataDirectory),false) active:hudController.isMenuVisible];
    }
    _lastActive=active;
    if(![NSFileManager.defaultManager fileExistsAtPath:NSBundle.mainBundle.executablePath])CFRunLoopStop(CFRunLoopGetMain());
}
- (BOOL)application:(UIApplication*)application didFinishLaunchingWithOptions:(NSDictionary*)options {
    (void)application;(void)options;
    hudStage.store("delegate.didFinishLaunching",std::memory_order_relaxed);
    _layoutObserved.store(false);_layoutTargetActive.store(false);
    @try {
        Class hostingClass=NSClassFromString(@"SBSAccessibilityWindowHostingController");
        Class orientationClass=NSClassFromString(@"FBSOrientationObserver");
        if(!hostingClass||!orientationClass){reportReady(@"Системные классы HUD недоступны");CFRunLoopStop(CFRunLoopGetMain());return NO;}
        hudStage.store("delegate.alloc_hosting",std::memory_order_relaxed);
        _hosting=[[hostingClass alloc]init];_orientation=[[orientationClass alloc]init];
        hudStage.store("delegate.alloc_controller",std::memory_order_relaxed);
        hudController=[[BezWriteViewController alloc]initWithHUDDataDirectory:dataDirectory];
        hudStage.store("delegate.alloc_window",std::memory_order_relaxed);
        self.window=[[BWDaemonWindow alloc]initWithFrame:UIScreen.mainScreen.bounds];
        self.window.backgroundColor=UIColor.clearColor;self.window.opaque=NO;self.window.windowLevel=10000010;
        self.window.rootViewController=hudController;
        hudStage.store("delegate.load_view",std::memory_order_relaxed);
        [hudController loadViewIfNeeded];
        if(!hudController.isReady){reportReady(hudController.startupError?:@"Не удалось подготовить Metal HUD");return NO;}
        hudStage.store("delegate.show_window",std::memory_order_relaxed);
        BWDiagnosticEvent(@"hud.window-show",@"Showing main HUD window");
        self.window.hidden=NO;[self.window makeKeyAndVisible];[hudController.view layoutIfNeeded];
        _mainSecureField=bwAttachSecureContainer(self.window,hudController.view);
        hudStage.store("delegate.button_window",std::memory_order_relaxed);
        CGRect screen=UIScreen.mainScreen.bounds;
        CGRect pillRect=CGRectMake(CGRectGetMidX(screen)-62.0,48.0,124.0,40.0);
        BWDiagnosticEvent(@"hud.button-window",[NSString stringWithFormat:@"pill frame=%.1f,%.1f %.1fx%.1f",pillRect.origin.x,pillRect.origin.y,pillRect.size.width,pillRect.size.height]);
        _pillController=[BWPillViewController new];
        __weak BWPillViewController* weakPill=_pillController;
        _pillController.onToggle=^{
            [hudController toggleHUD];
            self.window.userInteractionEnabled=hudController.isMenuVisible;
            hudController.view.userInteractionEnabled=hudController.isMenuVisible;
            [weakPill applyPalette:bezwrite::appearancePalette(bezwrite::loadAppearance(dataDirectory),false) active:hudController.isMenuVisible];
            BWDiagnosticEvent(@"hud.pill-tap",hudController.isMenuVisible?@"menu opened":@"menu closed");
        };
        _button=[[BWDaemonWindow alloc]initWithFrame:pillRect];
        _button.buttonWindow=YES;_button.backgroundColor=UIColor.clearColor;_button.opaque=NO;
        _button.windowLevel=self.window.windowLevel+1;_button.rootViewController=_pillController;
        _button.hidden=NO;
        [_pillController loadViewIfNeeded];
        _pillSecureField=bwAttachSecureContainer(_button,_pillController.view);
        if(![_hosting respondsToSelector:@selector(registerWindowWithContextID:atLevel:)]){reportReady(@"Window hosting API недоступен");return NO;}
        if(![self registerHostedWindow:self.window label:@"main"])return NO;
        if(![self registerHostedWindow:_button label:@"button"])return NO;
        hudStage.store("delegate.layout_monitor",std::memory_order_relaxed);
        Class monitorClass=NSClassFromString(@"FBSDisplayLayoutMonitor");
        Class configClass=NSClassFromString(@"FBSDisplayLayoutMonitorConfiguration");
        if(monitorClass&&configClass&&[configClass respondsToSelector:@selector(configurationForDefaultMainDisplayMonitor)]&&[monitorClass respondsToSelector:@selector(monitorWithConfiguration:)]) {
            id<BWDisplayLayoutMonitorConfig> cfg=[(Class<BWDisplayLayoutMonitorConfig>)configClass configurationForDefaultMainDisplayMonitor];
            __weak BWDaemonDelegate* weakSelf=self;
            if([cfg respondsToSelector:@selector(setTransitionHandler:)]) {
                [cfg setTransitionHandler:^(id,id layout,id){[weakSelf updateLayout:layout];}];
            }
            _layoutMonitor=[(Class<BWDisplayLayoutMonitor>)monitorClass monitorWithConfiguration:cfg];
            BWDiagnosticEvent(@"hud.layout-monitor",_layoutMonitor?@"FBSDisplayLayoutMonitor active":@"monitorWithConfiguration returned nil; using process fallback");
        }else if(monitorClass&&[monitorClass respondsToSelector:@selector(sharedMonitorForDisplayType:)]) {
            _layoutMonitor=[(Class<BWDisplayLayoutMonitor>)monitorClass sharedMonitorForDisplayType:0];
            BWDiagnosticEvent(@"hud.layout-monitor",_layoutMonitor?@"sharedMonitorForDisplayType active":@"sharedMonitor returned nil; using process fallback");
        }else {
            BWDiagnosticEvent(@"hud.layout-monitor",@"FBSDisplayLayoutMonitor unavailable; using process fallback");
        }
        hudStage.store("delegate.report_ready",std::memory_order_relaxed);
        reportReady(nil);
        hudStage.store("delegate.start_timer",std::memory_order_relaxed);
        _timer=dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER,0,0,dispatch_get_main_queue());
        __weak BWDaemonDelegate* weakSelf=self;
        dispatch_source_set_timer(_timer,dispatch_time(DISPATCH_TIME_NOW,0),NSEC_PER_SEC/4,NSEC_PER_SEC/40);
        dispatch_source_set_event_handler(_timer,^{[weakSelf tick];});dispatch_resume(_timer);
        [self tick];
        hudStage.store("delegate.running",std::memory_order_relaxed);
        return YES;
    }@catch(NSException* exception){reportReady(exception.reason?:@"Ошибка регистрации окна HUD");return NO;}
}
- (UIInterfaceOrientationMask)application:(UIApplication*)app supportedInterfaceOrientationsForWindow:(UIWindow*)window {(void)app;(void)window;return UIInterfaceOrientationMaskPortrait;}
- (void)dealloc{if(_timer)dispatch_source_cancel(_timer);if(_layoutMonitor&&[_layoutMonitor respondsToSelector:@selector(invalidate)])[_layoutMonitor invalidate];[_orientation invalidate];}
@end

static std::atomic<int> touchSampleCount{0};
static std::atomic<bool> iohidFingerDown{false};
static void deliverHIDTouch(CGPoint rawPoint,UITouchPhase phase,const char* sourceTag) {
    dispatch_async(dispatch_get_main_queue(),^{
        if(!targetVisible.load())return;
        CGRect screen=UIScreen.mainScreen.bounds;
        CGFloat scale=UIScreen.mainScreen.scale>0?UIScreen.mainScreen.scale:1.0;
        CGPoint point=rawPoint;
        if(point.x>=0&&point.x<=1.0&&point.y>=0&&point.y<=1.0&&(point.x>0||point.y>0)) {
            point=CGPointMake(point.x*screen.size.width,point.y*screen.size.height);
        }else if(point.x>screen.size.width*1.05||point.y>screen.size.height*1.05) {
            point=CGPointMake(point.x/scale,point.y/scale);
        }
        if(phase==UITouchPhaseBegan&&touchSampleCount.fetch_add(1)<8) {
            BWDiagnosticEvent(@"hud.touch-sample",[NSString stringWithFormat:@"src=%s raw=(%.3f,%.3f) pt=(%.1f,%.1f) screen=(%.0fx%.0f@%.1f)",sourceTag,rawPoint.x,rawPoint.y,point.x,point.y,screen.size.width,screen.size.height,scale]);
        }
        if(activeDaemonDelegate)[activeDaemonDelegate handleHIDPoint:point phase:phase];
        else [hudController handleHostTouchAtScreenPoint:point phase:phase];
    });
}
static void iohidTouchCallback(void*,void*,IOHIDServiceRef,IOHIDEventRef event) {
    if(!targetVisible.load()||!event)return;
    @autoreleasepool {
        if(IOHIDEventGetType&&IOHIDEventGetFloatValue&&IOHIDEventGetIntegerValue) {
            constexpr uint32_t kDigitizerType=11;
            if(IOHIDEventGetType(event)==kDigitizerType) {
                IOHIDEventRef sub=event;
                if(IOHIDEventGetChildren) {
                    CFArrayRef children=IOHIDEventGetChildren(event);
                    if(children&&CFArrayGetCount(children)>0) {
                        sub=(IOHIDEventRef)CFArrayGetValueAtIndex(children,0);
                    }
                }
                constexpr uint32_t kFieldX=(kDigitizerType<<16)|0;
                constexpr uint32_t kFieldY=(kDigitizerType<<16)|1;
                constexpr uint32_t kFieldTouch=(kDigitizerType<<16)|9;
                const double x=IOHIDEventGetFloatValue(sub,kFieldX);
                const double y=IOHIDEventGetFloatValue(sub,kFieldY);
                const bool down=IOHIDEventGetIntegerValue(sub,kFieldTouch)!=0;
                const bool prev=iohidFingerDown.exchange(down);
                UITouchPhase phase;
                if(down&&!prev)phase=UITouchPhaseBegan;
                else if(down&&prev)phase=UITouchPhaseMoved;
                else if(!down&&prev)phase=UITouchPhaseEnded;
                else return;
                deliverHIDTouch(CGPointMake(CGFloat(x),CGFloat(y)),phase,"iohid");
                return;
            }
        }
        if(!eventClass)return;
        id<BWAXEvent> rep=[(Class<BWAXEvent>)eventClass representationWithHIDEvent:event hidStreamIdentifier:@"UIApplicationEvents"];
        if(!rep||![rep handInfo])return;
        UITouchPhase phase;
        if(rep.isTouchDown)phase=UITouchPhaseBegan;else if(rep.isMove)phase=UITouchPhaseMoved;
        else if(rep.isCancel)phase=UITouchPhaseCancelled;else if(rep.isLift)phase=UITouchPhaseEnded;else return;
        CGPoint rawPoint=[rep location];
        if(rawPoint.x==0&&rawPoint.y==0) {
            @try {
                id hand=[rep handInfo];
                if([hand respondsToSelector:@selector(paths)]) {
                    NSArray* paths=[(id)hand performSelector:@selector(paths)];
                    id first=paths.firstObject;
                    if(first&&[first respondsToSelector:@selector(pathLocation)]) {
                        NSValue* v=[first valueForKey:@"pathLocation"];
                        if(v)rawPoint=v.CGPointValue;
                    }
                }
            }@catch(NSException*){}
        }
        deliverHIDTouch(rawPoint,phase,"ax");
    }
}
static void touchCallback(void* a,void* b,IOHIDServiceRef c,IOHIDEventRef event) {
    iohidTouchCallback(a,b,c,event);
}

int BWRunHUD(int argc,char** argv) {
    crashLogFD=fcntl(199,F_DUPFD_CLOEXEC,3);
    installHUDCrashHandlers();
    hudStage.store("hud.init_diag",std::memory_order_relaxed);
    BWDiagnosticsInitialize(@"hud",nil,199);close(199);
    BWDiagnosticEvent(@"hud.entry",[NSString stringWithFormat:@"argc=%d",argc]);
    if(argc!=5)return 2;
    std::string launchStop=argv[4];
    if(!launchStop.starts_with("dev.gotovoid.BezWrite.hud.launch.")||launchStop.size()>128)return 2;
    char* end=nullptr;long fd=strtol(argv[3],&end,10);if(!end||*end||fd!=198)return 2;
    readyDescriptor=int(fd);signal(SIGPIPE,SIG_IGN);signal(SIGHUP,SIG_IGN);
    if(geteuid()!=0) {
        const int gidResult=setgid(0);const int uidResult=setuid(0);
        BWDiagnosticEvent(@"hud.root-elevate",[NSString stringWithFormat:@"setgid=%d setuid=%d uid=%u euid=%u gid=%u egid=%u",gidResult,uidResult,unsigned(getuid()),unsigned(geteuid()),unsigned(getgid()),unsigned(getegid())]);
    }
    BWDiagnosticEvent(@"hud.identity",[NSString stringWithFormat:@"uid=%u euid=%u gid=%u egid=%u",unsigned(getuid()),unsigned(geteuid()),unsigned(getgid()),unsigned(getegid())]);
    dataDirectory=[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[2]] isDirectory:YES];
    BWDiagnosticEvent(@"hud.lock-open",dataDirectory.path);
    int lockFile=open([[dataDirectory.path stringByAppendingPathComponent:@".BezWrite.hud.lock"] fileSystemRepresentation],O_CREAT|O_RDWR,0666);
    if(lockFile>=0)fchmod(lockFile,0666);
    if(lockFile<0){const int error=errno;NSString* message=[NSString stringWithFormat:@"Не удалось открыть lock-файл HUD: %s (errno %d)",strerror(error),error];NSLog(@"BezWrite HUD directory %@, uid %u: %@",dataDirectory.path,unsigned(geteuid()),message);reportReady(message);return 1;}
    bool locked=false;
    for(int i=0;i<40;++i){if(flock(lockFile,LOCK_EX|LOCK_NB)==0){locked=true;break;}usleep(50000);}
    if(!locked){close(lockFile);reportReady(@"Предыдущий HUD ещё завершает работу");return 1;}
    @try {
        if(!GSInitialize||!GSEventInitialize||!GSEventPushRunLoopMode||!BKSDisplayServicesStart||!UIApplicationInitialize||!UIApplicationInstantiateSingleton||!BKSHIDEventRegisterEventCallback){reportReady(@"Необходимые системные API отсутствуют");close(lockFile);return 1;}
        hudStage.store("hud.load_frameworks",std::memory_order_relaxed);
        [[NSBundle bundleWithPath:@"/System/Library/PrivateFrameworks/AccessibilityUtilities.framework"]load];
        [[NSBundle bundleWithPath:@"/System/Library/PrivateFrameworks/FrontBoardServices.framework"]load];
        eventClass=NSClassFromString(@"AXEventRepresentation");
        if(!eventClass){reportReady(@"Accessibility event API недоступен");close(lockFile);return 1;}
        hudStage.store("hud.uikit_init",std::memory_order_relaxed);
        [UIScreen initialize];CFRunLoopGetCurrent();GSInitialize();BKSDisplayServicesStart();UIApplicationInitialize();
        UIApplicationInstantiateSingleton(BWDaemonApplication.class);
        static BWDaemonDelegate* delegate=[BWDaemonDelegate new];activeDaemonDelegate=delegate;UIApplication.sharedApplication.delegate=delegate;
        [UIApplication.sharedApplication _accessibilityInit];[NSRunLoop currentRunLoop];
        BKSHIDEventRegisterEventCallback(touchCallback);GSEventInitialize(false);GSEventPushRunLoopMode(kCFRunLoopDefaultMode);
        IOHIDEventSystemClientRef hidClient=nullptr;
        if(IOHIDEventSystemClientCreateWithType)hidClient=IOHIDEventSystemClientCreateWithType(kCFAllocatorDefault,1,nullptr);
        if(!hidClient&&IOHIDEventSystemClientCreate)hidClient=IOHIDEventSystemClientCreate(kCFAllocatorDefault);
        if(hidClient&&IOHIDEventSystemClientScheduleWithRunLoop&&IOHIDEventSystemClientRegisterEventCallback) {
            IOHIDEventSystemClientScheduleWithRunLoop(hidClient,CFRunLoopGetMain(),kCFRunLoopDefaultMode);
            IOHIDEventSystemClientRegisterEventCallback(hidClient,iohidTouchCallback,nullptr,nullptr);
            BWDiagnosticEvent(@"hud.iohid-client",@"IOHIDEventSystemClient monitor registered on main runloop");
        }else {
            BWDiagnosticEvent(@"hud.iohid-client",@"IOHIDEventSystemClient unavailable; relying on BKSHID callback");
        }
        int token=-1,launchToken=-1;
        void (^stop)(int)=^(int){targetVisible=false;[hudController shutdownHost];CFRunLoopStop(CFRunLoopGetMain());};
        notify_register_dispatch(stopNotification,&token,dispatch_get_main_queue(),stop);
        notify_register_dispatch(launchStop.c_str(),&launchToken,dispatch_get_main_queue(),stop);
        hudStage.store("hud.complete_and_run_plugin",std::memory_order_relaxed);
        [UIApplication.sharedApplication __completeAndRunAsPlugin];
        hudStage.store("hud.runloop",std::memory_order_relaxed);
        if(!hostFailed&&hudController.isReady)CFRunLoopRun();
        if(!hostRegistered&&readyDescriptor>=0)reportReady(@"UIKit не завершил подготовку HUD");
        if(token>=0)notify_cancel(token);if(launchToken>=0)notify_cancel(launchToken);[hudController shutdownHost];close(lockFile);return 0;
    }@catch(NSException* exception){reportReady(exception.reason?:@"Ошибка запуска системного HUD");close(lockFile);return 1;}
}
#endif

