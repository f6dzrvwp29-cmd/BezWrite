#import "BezWriteViewController.h"
#import "HUDHost.h"
#import "MetalRenderer.h"
#import "Diagnostics.h"
#include "StoragePaths.hpp"
#include "AppearanceStore.hpp"
#import "ProfileLoader.hpp"
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "MachReader.hpp"
#include "CaptureWorker.hpp"
#include "GameProcess.hpp"
#include "BundledProfile.hpp"
#include "AppStorage.hpp"
#include <unistd.h>
#include "menu.hpp"
#import <QuartzCore/QuartzCore.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <charconv>
#include <exception>

namespace {
struct BWBezGUIScope {
    BezGUI::Context* previous;
    explicit BWBezGUIScope(BezGUI::Context* context):previous(BezGUI::GetCurrentContext()){BezGUI::SetCurrentContext(context);}
    ~BWBezGUIScope(){BezGUI::SetCurrentContext(previous);}
};
}
@interface BWTouchView:MTKView<UIKeyInput>
@property(nonatomic)float logicalScale;
@property(nonatomic,assign)BezGUI::Context* ownedContext;
@property(nonatomic)BOOL manualInput;
@end
@implementation BWTouchView
- (BOOL)canBecomeFirstResponder{return YES;}
- (BOOL)hasText{return YES;}
- (UIKeyboardType)keyboardType{return UIKeyboardTypeDefault;}
- (UITextAutocorrectionType)autocorrectionType{return UITextAutocorrectionTypeNo;}
- (void)insertText:(NSString*)text {
    if(!self.ownedContext)return;BWBezGUIScope context(self.ownedContext);
    if(!BezGUI::GetCurrentContext())return;
    if([text isEqualToString:@"\n"]){BezGUI::GetIO().AddKeyEvent(BezGUI::KeyEnter,true);BezGUI::GetIO().AddKeyEvent(BezGUI::KeyEnter,false);}
    else BezGUI::GetIO().AddInputCharactersUTF8(text.UTF8String);
}
- (void)deleteBackward {
    if(!self.ownedContext)return;BWBezGUIScope context(self.ownedContext);
    if(!BezGUI::GetCurrentContext())return;
    BezGUI::GetIO().AddKeyEvent(BezGUI::KeyBackspace,true);BezGUI::GetIO().AddKeyEvent(BezGUI::KeyBackspace,false);
}
- (void)feed:(NSSet<UITouch*>*)touches down:(BOOL)down {
    if(self.manualInput||!self.ownedContext)return;BWBezGUIScope context(self.ownedContext);
    if(!BezGUI::GetCurrentContext())return;
    UITouch* touch=touches.anyObject;if(!touch)return;
    CGPoint p=[touch locationInView:self];float scale=MAX(.01f,self.logicalScale);
    BezGUI::GetIO().AddMouseSourceEvent(BezGUI::MouseSourceTouchScreen);
    BezGUI::GetIO().AddMousePosEvent(p.x/scale,p.y/scale);BezGUI::GetIO().AddMouseButtonEvent(0,down);
}
- (void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{[self feed:touches down:YES];}
- (void)touchesMoved:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{[self feed:touches down:YES];}
- (void)touchesEnded:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{[self feed:touches down:NO];}
- (void)touchesCancelled:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{[self feed:touches down:NO];}
@end

@interface BezWriteViewController()<MTKViewDelegate,UIDocumentPickerDelegate>
@property(nonatomic,readwrite,getter=isReady)BOOL ready;
@property(nonatomic,copy,readwrite)NSString* startupError;
@end
@implementation BezWriteViewController {
    BezGUI::Context* _bezguiContext;
    BWTouchView* _surface;
    BWMetalRenderer* _renderer;
    id<MTLCommandQueue> _commands;
    std::unique_ptr<velocity_ui::Menu> _menu;
    bezwrite::MachReader _memory;
    bezwrite::Overlay _overlay;
    std::shared_ptr<const bezwrite::Profile> _profile;
    std::optional<std::array<std::uint8_t,16>> _observedUuid;
    std::unique_ptr<bezwrite::CaptureWorker> _worker;
    std::shared_ptr<const bezwrite::Capture> _displayedCapture;
    BOOL _localGame,_externalHUD,_hostTargetActive,_hostButtonDown,_menuVisible,_connecting,_autoReconnect;
    BOOL _centerTapDown;
    CGPoint _centerTapStart;
    CFTimeInterval _lastCenterTapTime;
    NSURL* _dataDirectory;
    UIButton* _menuToggle;
    int _targetPid;
    __weak UIWindow* _priorKeyWindow;
    bezwrite::Address _moduleBase;
    std::atomic<std::uint64_t> _generation;
    dispatch_queue_t _readerQueue;
    dispatch_source_t _retryTimer,_displayTimer;
    CFTimeInterval _lastFrame;
}
- (instancetype)initWithLocalGame:(BOOL)localGame {
    if((self=[super initWithNibName:nil bundle:nil])){_localGame=localGame;_menuVisible=!localGame;_autoReconnect=localGame;}
    return self;
}
- (instancetype)init {return [self initWithLocalGame:NO];}
- (instancetype)initWithHUDDataDirectory:(NSURL*)directory {
    if((self=[self initWithLocalGame:NO])){_externalHUD=YES;_menuVisible=NO;_autoReconnect=YES;_dataDirectory=directory;}
    return self;
}
- (void)setHostTargetActive:(BOOL)active {
    if(_hostTargetActive==active)return;_hostTargetActive=active;
    if(active){_surface.paused=_externalHUD;_lastFrame=0;}
    else {if(_menuVisible)[self toggleHUD];[self disconnect];_surface.paused=YES;}
}
- (CGRect)hostButtonScreenRect {
    if(!_menuToggle.window)return CGRectZero;
    CGRect rect=[_menuToggle convertRect:_menuToggle.bounds toView:self.view.window];
    return [self.view.window convertRect:rect toCoordinateSpace:UIScreen.mainScreen.coordinateSpace];
}
- (void)handleHostTouchAtScreenPoint:(CGPoint)point phase:(UITouchPhase)phase {
    if(!_externalHUD||!_hostTargetActive||!_bezguiContext)return;
    if(!_menuVisible) {
        CGRect screen=UIScreen.mainScreen.bounds;
        const CGFloat cx=CGRectGetMidX(screen),cy=CGRectGetMidY(screen);
        const BOOL inCenter=std::fabs(point.x-cx)<=screen.size.width*0.25&&std::fabs(point.y-cy)<=screen.size.height*0.25;
        if(phase==UITouchPhaseBegan) {
            _centerTapDown=inCenter;_centerTapStart=point;
        }else if(phase==UITouchPhaseEnded&&_centerTapDown) {
            _centerTapDown=NO;
            const CGFloat dx=point.x-_centerTapStart.x,dy=point.y-_centerTapStart.y;
            if(inCenter&&(dx*dx+dy*dy)<=45.0*45.0) {
                const CFTimeInterval now=CACurrentMediaTime();
                if(_lastCenterTapTime>0&&(now-_lastCenterTapTime)<=0.45) {
                    _lastCenterTapTime=0;
                    [self toggleHUD];
                }else {
                    _lastCenterTapTime=now;
                }
            }
        }else if(phase==UITouchPhaseCancelled) {
            _centerTapDown=NO;
        }
        return;
    }
    BOOL button=CGRectContainsPoint([self hostButtonScreenRect],point);
    if(phase==UITouchPhaseBegan)_hostButtonDown=button;
    if(_hostButtonDown){if(phase==UITouchPhaseEnded){_hostButtonDown=NO;if(button)[self toggleHUD];}else if(phase==UITouchPhaseCancelled)_hostButtonDown=NO;return;}
    CGPoint window=[self.view.window convertPoint:point fromCoordinateSpace:UIScreen.mainScreen.coordinateSpace];
    CGPoint local=[_surface convertPoint:window fromView:self.view.window];
    BWBezGUIScope context(_bezguiContext);auto& io=BezGUI::GetIO();
    io.AddMouseSourceEvent(BezGUI::MouseSourceTouchScreen);
    io.AddMousePosEvent(local.x/MAX(.01f,_surface.logicalScale),local.y/MAX(.01f,_surface.logicalScale));
    io.AddMouseButtonEvent(0,phase==UITouchPhaseBegan||phase==UITouchPhaseMoved);
}
- (void)shutdownHost {[self disconnect];[self shutdownRendering];}

- (BOOL)isMenuVisible {return _menuVisible;}
- (BOOL)hideFromCapture {return _menu&&_menu->settings().hideFromCapture?YES:NO;}
- (void)toggleHUD {
    _menuVisible=!_menuVisible;_surface.userInteractionEnabled=_menuVisible;
    if(_externalHUD)_menuToggle.hidden=YES;
    if(_menuVisible) {
        NSArray<UIWindow*>* windows=self.view.window.windowScene?self.view.window.windowScene.windows:UIApplication.sharedApplication.windows;
        for(UIWindow* window in windows)if(window.isKeyWindow&&window!=self.view.window){_priorKeyWindow=window;break;}
        [self.view.window makeKeyWindow];
    }else {
        if(_bezguiContext){BWBezGUIScope context(_bezguiContext);BezGUI::GetIO().ClearInputKeys();BezGUI::GetIO().ClearInputCharacters();}
        [_surface resignFirstResponder];[_priorKeyWindow makeKeyWindow];_priorKeyWindow=nil;
    }
}
- (void)resumeLocalGame {
    if(_externalHUD)return;
    _surface.paused=NO;_lastFrame=0;
    if(_localGame&&_autoReconnect&&self.ready)[self connect];
}
- (void)suspendReading {
    if(_externalHUD)return;
    if(_localGame&&_menuVisible)[self toggleHUD];
    [self disconnect];_surface.paused=YES;
}
- (void)viewDidLoad {
    [super viewDidLoad];_generation=0;_moduleBase=0;
    BWDiagnosticEvent(@"graphics.begin",_externalHUD?@"HUD process":@"application menu");
    _worker=std::make_unique<bezwrite::CaptureWorker>(_memory);
    self.view.opaque=!(_localGame||_externalHUD);
    self.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    self.view.backgroundColor=(_localGame||_externalHUD)?UIColor.clearColor:[UIColor colorWithWhite:.035 alpha:1];
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    BWDiagnosticEvent(@"metal.device",device.name?:@"MTLCreateSystemDefaultDevice returned nil");
    if(!device){
        NSString* message=[NSString stringWithFormat:@"Metal недоступен процессу %@ (iOS %@, UID %u). MTLCreateSystemDefaultDevice вернул nil; причина не определена.",_externalHUD?@"HUD":@"приложения",UIDevice.currentDevice.systemVersion,unsigned(geteuid())];
        NSLog(@"BezWrite: %@",message);[self showError:message];return;
    }
    BEZGUI_CHECKVERSION();auto* previousContext=BezGUI::GetCurrentContext();_bezguiContext=BezGUI::CreateContext();
    BezGUI::SetCurrentContext(previousContext);BWBezGUIScope context(_bezguiContext);
    auto& io=BezGUI::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;
    auto& platform=BezGUI::GetPlatformIO();
    platform.Platform_GetClipboardTextFn=[](BezGUI::Context*)->const char* {
        static std::string clipboard;NSString* value=UIPasteboard.generalPasteboard.string;
        const char* utf8=value.UTF8String;clipboard=utf8?utf8:"";return clipboard.c_str();
    };
    platform.Platform_SetClipboardTextFn=[](BezGUI::Context*,const char* value){
        UIPasteboard.generalPasteboard.string=[NSString stringWithUTF8String:value?:""]?:@"";
    };
    io.BackendPlatformName="BezWrite_iOS_UIKit";io.BackendRendererName="BezWrite_Metal";
    NSError* storageError=nil;NSURL* documents=bezwrite::writableDataDirectory(_dataDirectory,&storageError);
    if(!documents)BWDiagnosticEvent(@"menu.persistence-unavailable",storageError.description);
    NSURL* appSupport=[[NSFileManager defaultManager] URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject;
    NSURL* configDir=appSupport?[appSupport URLByAppendingPathComponent:@"BezWrite/store" isDirectory:YES]:documents;
    if(configDir)[[NSFileManager defaultManager] createDirectoryAtURL:configDir withIntermediateDirectories:YES attributes:nil error:nil];
    _menu=std::make_unique<velocity_ui::Menu>(configDir?std::filesystem::path(configDir.path.UTF8String)/".configs.dat":std::filesystem::path{});
    const auto appearance=bezwrite::loadAppearance(_dataDirectory);
    _menu->accentPalette=appearance.palette;_menu->language=appearance.language;
    NSData* bundled=[NSData dataWithBytes:bezwrite::bundledProfile length:sizeof(bezwrite::bundledProfile)-1];
    std::string reason;auto profile=bezwrite::loadProfile(bundled,reason);
    if(profile){_profile=std::make_shared<const bezwrite::Profile>(std::move(*profile));_menu->profileName=_profile->name;_menu->connectionStatus=reason;}
    else {[self showError:[NSString stringWithUTF8String:reason.c_str()]?:@"Не удалось загрузить профиль"];return;}
    NSError* error=nil;_renderer=[[BWMetalRenderer alloc]initWithDevice:device error:&error];
    BWDiagnosticEvent(@"metal.renderer",_renderer?@"ready":(error.description?:@"renderer returned nil without NSError"));
    if(!_renderer){[self showError:error.localizedDescription?:@"Не удалось подготовить отрисовку Metal"];return;}
    _commands=[device newCommandQueue];if(!_commands){[self showError:@"Не удалось создать очередь команд Metal"];return;}
    _surface=[[BWTouchView alloc]initWithFrame:self.view.bounds device:device];
    _surface.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    _surface.colorPixelFormat=MTLPixelFormatBGRA8Unorm;_surface.clearColor=MTLClearColorMake(0,0,0,0);
    _surface.opaque=NO;_surface.backgroundColor=UIColor.clearColor;_surface.multipleTouchEnabled=NO;
    _surface.manualInput=NO;_surface.ownedContext=_bezguiContext;_surface.userInteractionEnabled=_menuVisible;
    _surface.preferredFramesPerSecond=60;_surface.delegate=self;[self.view addSubview:_surface];
    _readerQueue=dispatch_queue_create("BezWrite.readonly",DISPATCH_QUEUE_SERIAL);
    if(_externalHUD) {
        _surface.paused=YES;
        _displayTimer=dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER,0,0,dispatch_get_main_queue());
        __weak BezWriteViewController* weakDisplay=self;
        dispatch_source_set_timer(_displayTimer,dispatch_time(DISPATCH_TIME_NOW,0),NSEC_PER_SEC/60,NSEC_PER_MSEC);
        dispatch_source_set_event_handler(_displayTimer,^{BezWriteViewController* owner=weakDisplay;if(owner&&owner->_hostTargetActive&&owner.isReady)[owner->_surface draw];});
        dispatch_resume(_displayTimer);
    }
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(suspendReading) name:UIApplicationWillResignActiveNotification object:nil];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(resumeLocalGame) name:UIApplicationDidBecomeActiveNotification object:nil];
    UIButton* home=[UIButton buttonWithType:UIButtonTypeSystem];_menuToggle=home;home.userInteractionEnabled=!_externalHUD;home.hidden=_externalHUD;home.translatesAutoresizingMaskIntoConstraints=NO;
    [home setImage:[UIImage systemImageNamed:_externalHUD?@"xmark":(_localGame?@"slider.horizontal.3":@"house")] forState:UIControlStateNormal];home.tintColor=UIColor.whiteColor;
    home.backgroundColor=[UIColor colorWithWhite:.06 alpha:.85];home.layer.cornerRadius=14;
    home.accessibilityLabel=(_localGame||_externalHUD)?@"Показать или скрыть меню BezWrite":@"Вернуться в лоадер";[home addTarget:self action:(_localGame||_externalHUD)?@selector(toggleHUD):@selector(returnToLoader) forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:home];
    [NSLayoutConstraint activateConstraints:@[[home.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor constant:8],
        [home.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-8],
        [home.widthAnchor constraintEqualToConstant:44],[home.heightAnchor constraintEqualToConstant:44]]];
    self.ready=YES;
    BWDiagnosticEvent(@"graphics.ready",@"Metal view, renderer and command queue initialized");
    if(_localGame||_externalHUD) {
        _menu->pidText=std::to_string(getpid());
        _retryTimer=dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER,0,0,dispatch_get_main_queue());
        dispatch_source_set_timer(_retryTimer,dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),NSEC_PER_SEC,NSEC_PER_SEC/10);
        __weak BezWriteViewController* weakSelf=self;
        dispatch_source_set_event_handler(_retryTimer,^{
            BezWriteViewController* owner=weakSelf;
            if(!owner||!owner->_autoReconnect||owner->_connecting||!owner.isReady||
                (!owner->_externalHUD&&UIApplication.sharedApplication.applicationState!=UIApplicationStateActive))return;
            if(owner->_externalHUD) {
                if(!owner->_hostTargetActive)return;
                std::string reason;int pid=bezwrite::findGameProcess(reason);
                if(pid!=owner->_targetPid){[owner disconnect];owner->_targetPid=pid;}
                if(!pid){owner->_menu->connectionStatus=reason;return;}
                owner->_menu->pidText=std::to_string(pid);
            }
            if(!owner->_moduleBase)[owner connect];
        });
        dispatch_resume(_retryTimer);if(_localGame)[self connect];
    }
}
- (void)showError:(NSString*)text {
    BWDiagnosticEvent(@"graphics.failed",text);
    if(!_externalHUD)dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{BWDiagnosticsCaptureSystemLog();});
    self.ready=NO;self.startupError=text;
    UILabel* label=[[UILabel alloc]initWithFrame:self.view.bounds];label.numberOfLines=0;label.textColor=UIColor.whiteColor;label.text=text;
    label.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;[self.view addSubview:label];
}
- (void)disconnect {
    if(_menu)_menu->flushSettings();
    ++_generation;_connecting=NO;if(_worker)_worker->stop();_displayedCapture.reset();_moduleBase=0;_overlay.reset();_observedUuid.reset();
    if(_menu)_menu->observedUuid.clear();
    if(_menu){_menu->connected=false;_menu->connectionStatus="Отключено";_menu->dataStatus="Ожидание матча";}
    if(_readerQueue)dispatch_async(_readerQueue,^{self->_memory.detach();});
    else _memory.detach();
    if(_bezguiContext){BWBezGUIScope context(_bezguiContext);BezGUI::GetIO().AddMouseButtonEvent(0,false);}
    [_surface resignFirstResponder];
}
- (void)shutdownRendering {
    if(!_bezguiContext)return;
    if(_worker)_worker->stop();
    if(_displayTimer){dispatch_source_cancel(_displayTimer);_displayTimer=nil;}
    _surface.paused=YES;_surface.userInteractionEnabled=NO;_surface.delegate=nil;_surface.ownedContext=nullptr;
    auto* previous=BezGUI::GetCurrentContext();auto* owned=_bezguiContext;
    BezGUI::SetCurrentContext(owned);_menu.reset();BezGUI::DestroyContext(owned);_bezguiContext=nullptr;
    if(previous&&previous!=owned)BezGUI::SetCurrentContext(previous);
    _renderer=nil;_commands=nil;self.ready=NO;
}
- (void)returnToLoader {
    _surface.paused=YES;[self disconnect];
    if(_readerQueue)dispatch_sync(_readerQueue,^{});
    [self shutdownRendering];[self dismissViewControllerAnimated:YES completion:nil];
}
- (void)connect {[self connectWithInspection:NO];}
- (void)connectWithInspection:(BOOL)inspectOnly {
    [self disconnect];
    if(_localGame)_menu->pidText=std::to_string(getpid());
    if(_externalHUD){if(!_hostTargetActive||_targetPid<=0){_menu->connectionStatus="Ожидаем Standoff 2";return;}_menu->pidText=std::to_string(_targetPid);}
    if(!_profile){_menu->connectionStatus="Сначала импортируйте профиль чтения игры";return;}
    if(!inspectOnly&&!_profile->moduleUuid){_menu->connectionStatus="Сначала прочитайте UUID выбранного модуля и подтвердите его использование";return;}
    int pid=0;bezwrite::Address suppliedBase=0;
    auto ps=_menu->pidText,bs=(_localGame||_externalHUD)?std::string{}:_menu->baseText;
    auto parsed=std::from_chars(ps.data(),ps.data()+ps.size(),pid);
    bool validBase=true;
    if(!bs.empty()) {
        auto base=std::from_chars(bs.data(),bs.data()+bs.size(),suppliedBase,16);
        validBase=base.ec==std::errc{}&&base.ptr==bs.data()+bs.size()&&suppliedBase>=0x10000;
    }
    if(parsed.ec!=std::errc{}||parsed.ptr!=ps.data()+ps.size()||pid<=0||!validBase) {
        _menu->connectionStatus="Введите PID больше нуля. Адрес модуля можно указать в hex или оставить пустым";return;
    }
    auto profile=_profile;auto generation=++_generation;
    _connecting=YES;
    _menu->connectionStatus=inspectOnly?"Запрашивается доступ и читается UUID модуля":"Проверяются разрешения и UUID модуля";
    dispatch_async(_readerQueue,^{
        std::string reason;bool ok=self->_localGame?self->_memory.attachSelf(reason):self->_memory.attach(pid,reason);auto base=suppliedBase;
        if(ok&&!base) {
            auto found=self->_memory.imageBase(profile->moduleName,reason);ok=found.has_value();if(found)base=*found;
        }
        std::optional<std::array<std::uint8_t,16>> observed;
        if(ok) {
            bezwrite::SnapshotReader reader(self->_memory);
            if(inspectOnly){observed=reader.inspectModule(base,reason);ok=observed.has_value();}
            else ok=reader.verifyModule(base,*profile,reason);
        }
        if(!ok||inspectOnly)self->_memory.detach();
        dispatch_async(dispatch_get_main_queue(),^{
            if(self->_generation!=generation)return;
            self->_connecting=NO;
            self->_moduleBase=ok&&!inspectOnly?base:0;self->_menu->connected=ok&&!inspectOnly;self->_menu->connectionStatus=reason;
            if(ok) {char text[32];std::snprintf(text,sizeof text,"%llx",static_cast<unsigned long long>(base));self->_menu->baseText=text;}
            if(ok&&!inspectOnly) {
                try {self->_worker->start(base,profile);}
                catch(const std::exception&){self->_menu->connected=false;self->_moduleBase=0;self->_menu->connectionStatus="Не удалось запустить поток чтения";self->_memory.detach();}
            }
            if(inspectOnly&&observed) {
                self->_observedUuid=observed;
                NSUUID* uuid=[[NSUUID alloc]initWithUUIDBytes:observed->data()];
                self->_menu->observedUuid=uuid.UUIDString.UTF8String;
            }
        });
    });
}
- (void)pinObservedIdentity {
    if(!_profile||!_observedUuid)return;
    auto profile=*_profile;profile.moduleUuid=*_observedUuid;
    profile.provenance+="; UUID выбран пользователем по запущенному модулю; поля в игре не проверены";
    _profile=std::make_shared<const bezwrite::Profile>(std::move(profile));
    _menu->profileName=_profile->name+" | UUID выбран; поля требуют проверки";
    _autoReconnect=_localGame||_externalHUD;
    [self connect];
}
- (void)importProfile {
    UIDocumentPickerViewController* picker=[[UIDocumentPickerViewController alloc]initForOpeningContentTypes:@[UTTypeJSON] asCopy:YES];
    picker.delegate=self;[self presentViewController:picker animated:YES completion:nil];
}
- (void)documentPicker:(UIDocumentPickerViewController*)controller didPickDocumentsAtURLs:(NSArray<NSURL*>*)urls {
    NSURL* url=urls.firstObject;if(!url)return;
    BOOL scoped=[url startAccessingSecurityScopedResource];
    NSNumber* length=nil;NSError* error=nil;[url getResourceValue:&length forKey:NSURLFileSizeKey error:&error];
    if(error||!length||length.unsignedLongLongValue>1024*1024) {
        if(scoped)[url stopAccessingSecurityScopedResource];
        _menu->connectionStatus="Файл недоступен или превышает 1 МиБ";return;
    }
    NSData* data=[NSData dataWithContentsOfURL:url options:0 error:&error];if(scoped)[url stopAccessingSecurityScopedResource];
    if(error||!data){_menu->connectionStatus=error?error.localizedDescription.UTF8String:"Не удалось прочитать файл";return;}
    std::string reason;auto profile=bezwrite::loadProfile(data,reason);if(!profile){_menu->connectionStatus=reason;return;}
    [self disconnect];_profile=std::make_shared<const bezwrite::Profile>(std::move(*profile));
    _menu->profileName=_profile->name+" | "+_profile->sourceBuild;_menu->connectionStatus=reason;
}
- (void)drawInMTKView:(MTKView*)view {
    if(!_menu||!_renderer||!_commands||!_bezguiContext)return;
    BWBezGUIScope context(_bezguiContext);
    auto pass=view.currentRenderPassDescriptor;auto drawable=view.currentDrawable;if(!pass||!drawable)return;
    CFTimeInterval now=CACurrentMediaTime();auto& io=BezGUI::GetIO();
    float scale=MIN(view.bounds.size.width/748.f,view.bounds.size.height/500.f);scale=MAX(.1f,scale);_surface.logicalScale=scale;
    io.DisplaySize={float(view.bounds.size.width/scale),float(view.bounds.size.height/scale)};
    io.DisplayFramebufferScale={float(view.drawableSize.width/io.DisplaySize.x),float(view.drawableSize.height/io.DisplaySize.y)};
    io.DeltaTime=_lastFrame?float(MIN(.1,MAX(.001,now-_lastFrame))):1.f/60;_lastFrame=now;
    if(_menuVisible&&io.WantTextInput&&!_surface.isFirstResponder)[_surface becomeFirstResponder];
    if((!_menuVisible||!io.WantTextInput)&&_surface.isFirstResponder)[_surface resignFirstResponder];
    const auto settings=_menu->settings();
    _worker->setActive(settings.players[0].enabled||settings.grenades||settings.aim.enabled);
    _worker->setOptions({settings.players[0].name||settings.players[1].name,settings.objects||settings.grenades});
    auto capture=_worker->latest();
    if(capture&&capture!=_displayedCapture) {
        _displayedCapture=capture;_menu->connected=capture->frame.valid;
        _menu->connectionStatus=capture->frame.status;
        _menu->dataStatus="Игроков: "+std::to_string(capture->frame.entities.size())+
            " | чтений: "+std::to_string(capture->readCalls)+" | ошибок: "+std::to_string(capture->readFailures);
    }
    BezGUI::NewFrame();
    if(_menuVisible)_menu->draw();else _menu->drawHud();
    if(_profile&&capture)_overlay.draw(capture->frame,settings,_profile->skeletonEdges);else _overlay.reset();
    BezGUI::Render();
    auto command=[_commands commandBuffer];auto encoder=[command renderCommandEncoderWithDescriptor:pass];
    if(command&&encoder){[_renderer draw:BezGUI::GetDrawData() encoder:encoder];[encoder endEncoding];[command presentDrawable:drawable];[command commit];}
    if(_menu->inspectRequested){_menu->inspectRequested=false;_autoReconnect=NO;[self connectWithInspection:YES];}
    if(_menu->pinRequested){_menu->pinRequested=false;[self pinObservedIdentity];}
    if(_menu->importRequested){_menu->importRequested=false;[self importProfile];}
    if(_menu->detachRequested){_menu->detachRequested=false;_autoReconnect=NO;[self disconnect];}
    if(_menu->unloadRequested){_menu->unloadRequested=false;_autoReconnect=NO;if(_externalHUD)BWStopHUD();else [self returnToLoader];}
    if(_menu->attachRequested){_menu->attachRequested=false;_autoReconnect=_localGame||_externalHUD;[self connect];}
}

- (void)mtkView:(MTKView*)view drawableSizeWillChange:(CGSize)size {
    _overlay.reset();if(_bezguiContext){BWBezGUIScope context(_bezguiContext);BezGUI::GetIO().AddMouseButtonEvent(0,false);}
}
- (BOOL)prefersStatusBarHidden{return YES;}

- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation{return UIInterfaceOrientationLandscapeRight;}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations{return _externalHUD?UIInterfaceOrientationMaskPortrait:UIInterfaceOrientationMaskLandscape;}
- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];_surface.delegate=nil;
    if(_retryTimer)dispatch_source_cancel(_retryTimer);
    if(_displayTimer)dispatch_source_cancel(_displayTimer);
    [self shutdownRendering];
}
@end

