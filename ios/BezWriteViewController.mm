#import "BezWriteViewController.h"
#import "MetalRenderer.h"
#import "ProfileLoader.hpp"
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "MachReader.hpp"
#include "menu.hpp"
#import <QuartzCore/QuartzCore.h>
#include <atomic>
#include <cstdio>
#include <charconv>
#include <mutex>

@interface BWTouchView:MTKView<UIKeyInput>
@property(nonatomic)float logicalScale;
@end
@implementation BWTouchView
- (BOOL)canBecomeFirstResponder{return YES;}
- (BOOL)hasText{return YES;}
- (UIKeyboardType)keyboardType{return UIKeyboardTypeDefault;}
- (UITextAutocorrectionType)autocorrectionType{return UITextAutocorrectionTypeNo;}
- (void)insertText:(NSString*)text {
    if(!ImGui::GetCurrentContext())return;
    if([text isEqualToString:@"\n"]){ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,true);ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,false);}
    else ImGui::GetIO().AddInputCharactersUTF8(text.UTF8String);
}
- (void)deleteBackward {
    if(!ImGui::GetCurrentContext())return;
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Backspace,true);ImGui::GetIO().AddKeyEvent(ImGuiKey_Backspace,false);
}
- (void)feed:(NSSet<UITouch*>*)touches down:(BOOL)down {
    if(!ImGui::GetCurrentContext())return;
    UITouch* touch=touches.anyObject;if(!touch)return;
    CGPoint p=[touch locationInView:self];float scale=MAX(.01f,self.logicalScale);
    ImGui::GetIO().AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
    ImGui::GetIO().AddMousePosEvent(p.x/scale,p.y/scale);ImGui::GetIO().AddMouseButtonEvent(0,down);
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
    ImGuiContext* _imguiContext;
    BWTouchView* _surface;
    BWMetalRenderer* _renderer;
    id<MTLCommandQueue> _commands;
    std::unique_ptr<velocity_ui::Menu> _menu;
    bezwrite::MachReader _memory;
    bezwrite::Overlay _overlay;
    std::shared_ptr<const bezwrite::Profile> _profile;
    std::optional<std::array<std::uint8_t,16>> _observedUuid;
    std::mutex _frameMutex;
    std::shared_ptr<const bezwrite::Frame> _frame;
    bezwrite::Address _moduleBase;
    std::atomic<bool> _busy;
    std::atomic<std::uint64_t> _generation;
    dispatch_queue_t _readerQueue;
    CFTimeInterval _lastFrame,_lastRead;
}
- (void)viewDidLoad {
    [super viewDidLoad];_busy=false;_generation=0;_moduleBase=0;
    self.view.backgroundColor=[UIColor colorWithWhite:.035 alpha:1];
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    if(!device){[self showError:@"Это устройство не поддерживает Metal"];return;}
    IMGUI_CHECKVERSION();_imguiContext=ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;
    auto& platform=ImGui::GetPlatformIO();
    platform.Platform_GetClipboardTextFn=[](ImGuiContext*)->const char* {
        static std::string clipboard;NSString* value=UIPasteboard.generalPasteboard.string;
        const char* utf8=value.UTF8String;clipboard=utf8?utf8:"";return clipboard.c_str();
    };
    platform.Platform_SetClipboardTextFn=[](ImGuiContext*,const char* value){
        UIPasteboard.generalPasteboard.string=[NSString stringWithUTF8String:value?:""]?:@"";
    };
    io.BackendPlatformName="BezWrite_iOS_UIKit";io.BackendRendererName="BezWrite_Metal";
    NSURL* documents=[NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    _menu=std::make_unique<velocity_ui::Menu>(std::filesystem::path(documents.path.UTF8String)/"BezWrite.profiles");
    NSURL* candidate=[NSBundle.mainBundle URLForResource:@"recovered-remaster" withExtension:@"json"];
    if(candidate) {
        std::string reason;auto profile=bezwrite::loadProfile([NSData dataWithContentsOfURL:candidate],reason);
        if(profile){_profile=std::make_shared<const bezwrite::Profile>(std::move(*profile));_menu->profileName=_profile->name;_menu->connectionStatus=reason;}
        else {[self showError:[NSString stringWithUTF8String:reason.c_str()]?:@"Не удалось загрузить профиль"];return;}
    }else {[self showError:@"Профиль чтения не найден"];return;}
    NSError* error=nil;_renderer=[[BWMetalRenderer alloc]initWithDevice:device error:&error];
    if(!_renderer){[self showError:error.localizedDescription?:@"Не удалось подготовить отрисовку Metal"];return;}
    _commands=[device newCommandQueue];if(!_commands){[self showError:@"Не удалось создать очередь команд Metal"];return;}
    _surface=[[BWTouchView alloc]initWithFrame:self.view.bounds device:device];
    _surface.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    _surface.colorPixelFormat=MTLPixelFormatBGRA8Unorm;_surface.clearColor=MTLClearColorMake(0,0,0,0);
    _surface.opaque=NO;_surface.backgroundColor=UIColor.clearColor;_surface.multipleTouchEnabled=NO;
    _surface.preferredFramesPerSecond=60;_surface.delegate=self;[self.view addSubview:_surface];
    _readerQueue=dispatch_queue_create("BezWrite.readonly",DISPATCH_QUEUE_SERIAL);
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(disconnect) name:UIApplicationWillResignActiveNotification object:nil];
    UIButton* home=[UIButton buttonWithType:UIButtonTypeSystem];home.translatesAutoresizingMaskIntoConstraints=NO;
    [home setImage:[UIImage systemImageNamed:@"house"] forState:UIControlStateNormal];home.tintColor=UIColor.whiteColor;
    home.backgroundColor=[UIColor colorWithWhite:.06 alpha:.85];home.layer.cornerRadius=14;
    home.accessibilityLabel=@"Вернуться в лоадер";[home addTarget:self action:@selector(returnToLoader) forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:home];
    [NSLayoutConstraint activateConstraints:@[[home.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor constant:8],
        [home.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-8],
        [home.widthAnchor constraintEqualToConstant:44],[home.heightAnchor constraintEqualToConstant:44]]];
    self.ready=YES;
}
- (void)showError:(NSString*)text {
    self.ready=NO;self.startupError=text;
    UILabel* label=[[UILabel alloc]initWithFrame:self.view.bounds];label.numberOfLines=0;label.textColor=UIColor.whiteColor;label.text=text;
    label.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;[self.view addSubview:label];
}
- (void)disconnect {
    if(_menu)_menu->flushSettings();
    ++_generation;_moduleBase=0;_overlay.reset();_observedUuid.reset();
    if(_menu)_menu->observedUuid.clear();
    {std::lock_guard lock(_frameMutex);_frame={};}
    if(_menu){_menu->connected=false;_menu->connectionStatus="Отключено";_menu->dataStatus="Нет свежих данных игры";}
    if(_readerQueue)dispatch_async(_readerQueue,^{self->_memory.detach();});
    else _memory.detach();
    if(ImGui::GetCurrentContext())ImGui::GetIO().AddMouseButtonEvent(0,false);
    [_surface resignFirstResponder];
}
- (void)shutdownRendering {
    if(!_imguiContext)return;
    _surface.paused=YES;_surface.userInteractionEnabled=NO;_surface.delegate=nil;
    auto* previous=ImGui::GetCurrentContext();auto* owned=_imguiContext;
    ImGui::SetCurrentContext(owned);_menu.reset();ImGui::DestroyContext(owned);_imguiContext=nullptr;
    if(previous&&previous!=owned)ImGui::SetCurrentContext(previous);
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
    if(!_profile){_menu->connectionStatus="Сначала импортируйте профиль чтения игры";return;}
    if(!inspectOnly&&!_profile->moduleUuid){_menu->connectionStatus="Сначала прочитайте UUID выбранного модуля и подтвердите его использование";return;}
    int pid=0;bezwrite::Address suppliedBase=0;
    auto ps=_menu->pidText,bs=_menu->baseText;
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
    _menu->connectionStatus=inspectOnly?"Запрашивается доступ и читается UUID модуля":"Проверяются разрешения и UUID модуля";
    dispatch_async(_readerQueue,^{
        std::string reason;bool ok=self->_memory.attach(pid,reason);auto base=suppliedBase;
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
            self->_moduleBase=ok&&!inspectOnly?base:0;self->_menu->connected=ok&&!inspectOnly;self->_menu->connectionStatus=reason;
            if(ok) {char text[32];std::snprintf(text,sizeof text,"%llx",static_cast<unsigned long long>(base));self->_menu->baseText=text;}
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
    if(!_menu||!_renderer||!_commands)return;
    auto pass=view.currentRenderPassDescriptor;auto drawable=view.currentDrawable;if(!pass||!drawable)return;
    CFTimeInterval now=CACurrentMediaTime();auto& io=ImGui::GetIO();
    float scale=MIN(view.bounds.size.width/748.f,view.bounds.size.height/500.f);scale=MAX(.1f,scale);_surface.logicalScale=scale;
    io.DisplaySize={float(view.bounds.size.width/scale),float(view.bounds.size.height/scale)};
    io.DisplayFramebufferScale={float(view.drawableSize.width/io.DisplaySize.x),float(view.drawableSize.height/io.DisplaySize.y)};
    io.DeltaTime=_lastFrame?float(MIN(.1,MAX(.001,now-_lastFrame))):1.f/60;_lastFrame=now;
    if(io.WantTextInput&&!_surface.isFirstResponder)[_surface becomeFirstResponder];
    if(!io.WantTextInput&&_surface.isFirstResponder)[_surface resignFirstResponder];
    ImGui::NewFrame();_menu->draw();
    std::shared_ptr<const bezwrite::Frame> frame;{std::lock_guard lock(_frameMutex);frame=_frame;}
    if(_profile&&frame)_overlay.draw(*frame,_menu->settings(),_profile->skeletonEdges);else _overlay.reset();
    ImGui::Render();
    auto command=[_commands commandBuffer];auto encoder=[command renderCommandEncoderWithDescriptor:pass];
    if(command&&encoder){[_renderer draw:ImGui::GetDrawData() encoder:encoder];[encoder endEncoding];[command presentDrawable:drawable];[command commit];}
    if(_menu->inspectRequested){_menu->inspectRequested=false;[self connectWithInspection:YES];}
    if(_menu->pinRequested){_menu->pinRequested=false;[self pinObservedIdentity];}
    if(_menu->importRequested){_menu->importRequested=false;[self importProfile];}
    if(_menu->detachRequested){_menu->detachRequested=false;[self disconnect];}
    if(_menu->attachRequested){_menu->attachRequested=false;[self connect];}
    if(_moduleBase&&_profile&&now-_lastRead>=1.0/30&&!_busy.exchange(true)) {
        _lastRead=now;auto profile=_profile;auto base=_moduleBase;auto generation=_generation.load();
        auto settings=_menu->settings();bezwrite::CaptureOptions options{settings.players[0].name||settings.players[1].name,settings.objects||settings.grenades};
        dispatch_async(_readerQueue,^{
            auto capture=bezwrite::SnapshotReader(self->_memory).capture(base,*profile,options);
            bool valid=capture.frame.valid;auto status=capture.frame.status;
            std::size_t names=0,bones=0,visibility=0,weapons=0;
            for(const auto& entity:capture.frame.entities) {
                names+=!entity.name.empty();bones+=!entity.bones.empty();
                visibility+=entity.visibilityKnown;weapons+=!entity.weapon.empty();
            }
            std::string availability="Игроков: "+std::to_string(capture.frame.entities.size())+" | имён: "+std::to_string(names)+" | скелетов: "+std::to_string(bones)+" | видимость: "+std::to_string(visibility)+" | оружие: "+std::to_string(weapons);
            if(self->_generation==generation){std::lock_guard lock(self->_frameMutex);self->_frame=std::make_shared<const bezwrite::Frame>(std::move(capture.frame));}
            self->_busy=false;
            dispatch_async(dispatch_get_main_queue(),^{if(self->_generation==generation){self->_menu->connectionStatus=status;self->_menu->connected=valid;self->_menu->dataStatus=valid?availability:"Нет достоверных данных игры";}});
        });
    }
}
- (void)mtkView:(MTKView*)view drawableSizeWillChange:(CGSize)size {
    _overlay.reset();if(ImGui::GetCurrentContext())ImGui::GetIO().AddMouseButtonEvent(0,false);
}
- (BOOL)prefersStatusBarHidden{return YES;}
- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation{return UIInterfaceOrientationLandscapeRight;}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations{return UIInterfaceOrientationMaskLandscape;}
- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];_surface.delegate=nil;
    [self shutdownRendering];
}
@end
