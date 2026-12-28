#import "LoaderViewController.h"
#import "Diagnostics.h"
#import "BezWriteViewController.h"
#import "HUDHost.h"
#include "HUDLaunchFlow.hpp"
#import "ProfileLoader.hpp"
#import <QuartzCore/QuartzCore.h>
#include "StartupFlow.hpp"
#include <cmath>

namespace {
UIColor* MDColor(unsigned rgb,CGFloat alpha=1){return [UIColor colorWithRed:((rgb>>16)&255)/255.0 green:((rgb>>8)&255)/255.0 blue:(rgb&255)/255.0 alpha:alpha];}
UIFont* MDFont(CGFloat size,UIFontWeight weight){
    UIFont* base=[UIFont systemFontOfSize:size weight:weight];
    UIFontDescriptor* rounded=[base.fontDescriptor fontDescriptorWithDesign:UIFontDescriptorSystemDesignRounded];
    return rounded?[UIFont fontWithDescriptor:rounded size:size]:base;
}
UILabel* MDLabel(NSString* text,CGFloat size,UIFontWeight weight,UIColor* color){
    UILabel* label=[UILabel new];label.translatesAutoresizingMaskIntoConstraints=NO;label.text=text;label.font=MDFont(size,weight);label.textColor=color;label.numberOfLines=0;return label;
}
UIBezierPath* MDFlower(CGPoint center,CGFloat radius,NSInteger petals){
    UIBezierPath* path=[UIBezierPath bezierPath];
    for(int i=0;i<=120;++i){const CGFloat angle=CGFloat(i)*2*M_PI/120;
        const CGFloat r=radius*(.86+.14*std::cos(angle*petals));
        CGPoint point={center.x+std::cos(angle)*r,center.y+std::sin(angle)*r};
        if(i==0)[path moveToPoint:point];else [path addLineToPoint:point];
    }
    [path closePath];return path;
}
}

@interface MDLaunchBackdrop:UIView
@end
@implementation MDLaunchBackdrop
- (void)drawRect:(CGRect)rect {
    [MDColor(0x141218) setFill];UIRectFill(self.bounds);
    const CGFloat w=self.bounds.size.width,h=self.bounds.size.height;
    [MDColor(0xD0BCFF,.065) setFill];[MDFlower({w-16,118},120,8) fill];
    [MDColor(0xEFB8C8,.045) setFill];[[UIBezierPath bezierPathWithRoundedRect:CGRectMake(-74,h-260,180,240) cornerRadius:78] fill];
    [MDColor(0xCCC2DC,.04) setFill];[[UIBezierPath bezierPathWithOvalInRect:CGRectMake(w-100,h-120,190,190)] fill];
}
@end

@interface MDLoadingGlyph:UIView
@property(nonatomic,strong)CAShapeLayer* glyph;
- (void)setRunning:(BOOL)running;
@end
@implementation MDLoadingGlyph
- (instancetype)initWithFrame:(CGRect)frame {
    self=[super initWithFrame:frame];if(!self)return nil;
    self.translatesAutoresizingMaskIntoConstraints=NO;self.userInteractionEnabled=NO;
    _glyph=[CAShapeLayer layer];_glyph.fillColor=MDColor(0x381E72).CGColor;[self.layer addSublayer:_glyph];return self;
}
- (CGSize)intrinsicContentSize{return CGSizeMake(26,26);}
- (void)layoutSubviews {
    [super layoutSubviews];_glyph.frame=self.bounds;
    _glyph.path=MDFlower(CGPointMake(self.bounds.size.width*.5,self.bounds.size.height*.5),MIN(self.bounds.size.width,self.bounds.size.height)*.48,6).CGPath;
}
- (void)setRunning:(BOOL)running {
    [_glyph removeAllAnimations];self.hidden=!running;
    if(running&&!UIAccessibilityIsReduceMotionEnabled()){
        CABasicAnimation* rotate=[CABasicAnimation animationWithKeyPath:@"transform.rotation.z"];
        rotate.fromValue=@0;rotate.toValue=@(2*M_PI);rotate.duration=1.7;rotate.repeatCount=HUGE_VALF;
        [_glyph addAnimation:rotate forKey:@"activity"];
    }
}
@end

@interface MDStartControl:UIControl
@property(nonatomic,strong)UILabel* caption;
@property(nonatomic,strong)UIImageView* play;
@property(nonatomic,strong)MDLoadingGlyph* activity;
@property(nonatomic,strong)UIStackView* content;
- (void)setBusy:(BOOL)busy;
@end
@implementation MDStartControl
- (instancetype)initWithFrame:(CGRect)frame {
    self=[super initWithFrame:frame];if(!self)return nil;
    self.translatesAutoresizingMaskIntoConstraints=NO;self.backgroundColor=MDColor(0xD0BCFF);self.layer.cornerRadius=40;
    self.isAccessibilityElement=YES;self.accessibilityTraits=UIAccessibilityTraitButton;self.accessibilityLabel=@"Start. Запустить Standoff 2";
    _caption=MDLabel(@"Start",24,UIFontWeightSemibold,MDColor(0x381E72));
    UIImageSymbolConfiguration* symbol=[UIImageSymbolConfiguration configurationWithPointSize:20 weight:UIImageSymbolWeightSemibold];
    _play=[[UIImageView alloc]initWithImage:[UIImage systemImageNamed:@"play.fill" withConfiguration:symbol]];_play.tintColor=MDColor(0x381E72);
    _activity=[MDLoadingGlyph new];_activity.hidden=YES;
    _content=[[UIStackView alloc]initWithArrangedSubviews:@[_activity,_play,_caption]];_content.translatesAutoresizingMaskIntoConstraints=NO;
    _content.spacing=13;_content.alignment=UIStackViewAlignmentCenter;_content.userInteractionEnabled=NO;[self addSubview:_content];
    [NSLayoutConstraint activateConstraints:@[[_content.centerXAnchor constraintEqualToAnchor:self.centerXAnchor],[_content.centerYAnchor constraintEqualToAnchor:self.centerYAnchor]]];
    return self;
}
- (void)setHighlighted:(BOOL)highlighted {
    [super setHighlighted:highlighted];
    const BOOL reduce=UIAccessibilityIsReduceMotionEnabled();
    [UIView animateWithDuration:reduce?0:.32 delay:0 usingSpringWithDamping:.65 initialSpringVelocity:.4 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction animations:^{
        self.transform=highlighted?CGAffineTransformMakeScale(.965,.965):CGAffineTransformIdentity;
        self.backgroundColor=MDColor(highlighted?0xBFA6F3:0xD0BCFF);
    } completion:nil];
}
- (BOOL)beginTracking:(UITouch*)touch withEvent:(UIEvent*)event{self.highlighted=YES;return self.enabled;}
- (BOOL)continueTracking:(UITouch*)touch withEvent:(UIEvent*)event{self.highlighted=CGRectContainsPoint(self.bounds,[touch locationInView:self]);return YES;}
- (void)endTracking:(UITouch*)touch withEvent:(UIEvent*)event{self.highlighted=NO;}
- (void)cancelTrackingWithEvent:(UIEvent*)event{self.highlighted=NO;}
- (BOOL)accessibilityActivate{if(!self.enabled)return NO;[self sendActionsForControlEvents:UIControlEventTouchUpInside];return YES;}
- (void)setBusy:(BOOL)busy {
    self.enabled=!busy;self.play.hidden=busy;[self.activity setRunning:busy];self.caption.text=busy?@"Подготовка":@"Start";
    self.accessibilityLabel=busy?@"Приложение подготавливается":@"Start. Запустить Standoff 2";
}
@end

@interface BWLoaderViewController()
@end
@implementation BWLoaderViewController {
    MDLaunchBackdrop* _backdrop;
    MDStartControl* _start;
    UILabel* _stageTitle;UILabel* _stageDetail;
    UIImageView* _stageIcon;
    UIButton* _telegram;
    UIButton* _menuButton;
    UIButton* _stopButton;
    UIButton* _logsButton;
    bezwrite::HUDLaunchFlow _hudFlow;
    BOOL _launchPending;
    BOOL _exportPending;
    bezwrite::StartupFlow _flow;
    NSUInteger _startEpoch;
    BOOL _visible;
}
- (BOOL)prefersStatusBarHidden{return NO;}
- (UIStatusBarStyle)preferredStatusBarStyle{return UIStatusBarStyleLightContent;}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations{return UIInterfaceOrientationMaskPortrait;}
- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation{return UIInterfaceOrientationPortrait;}
- (void)viewDidLoad {
    [super viewDidLoad];self.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    _backdrop=[MDLaunchBackdrop new];_backdrop.frame=self.view.bounds;_backdrop.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;[self.view addSubview:_backdrop];
    UIScrollView* scroll=[UIScrollView new];scroll.translatesAutoresizingMaskIntoConstraints=NO;scroll.showsVerticalScrollIndicator=NO;[self.view addSubview:scroll];
    UIView* content=[UIView new];content.translatesAutoresizingMaskIntoConstraints=NO;[scroll addSubview:content];
    UIView* mark=[UIView new];mark.translatesAutoresizingMaskIntoConstraints=NO;mark.backgroundColor=MDColor(0xEADDFF);mark.layer.cornerRadius=30;
    [mark.widthAnchor constraintEqualToConstant:104].active=YES;[mark.heightAnchor constraintEqualToConstant:104].active=YES;
    UILabel* initials=MDLabel(@"BW",35,UIFontWeightHeavy,MDColor(0x21005D));[mark addSubview:initials];
    [NSLayoutConstraint activateConstraints:@[[initials.centerXAnchor constraintEqualToAnchor:mark.centerXAnchor],[initials.centerYAnchor constraintEqualToAnchor:mark.centerYAnchor]]];
    UIView* markRow=[UIView new];markRow.translatesAutoresizingMaskIntoConstraints=NO;[markRow.heightAnchor constraintEqualToConstant:104].active=YES;[markRow addSubview:mark];
    [NSLayoutConstraint activateConstraints:@[[mark.leadingAnchor constraintEqualToAnchor:markRow.leadingAnchor],[mark.centerYAnchor constraintEqualToAnchor:markRow.centerYAnchor]]];
    UILabel* eyebrow=MDLabel(@"ПАНЕЛЬ ЗАПУСКА",12,UIFontWeightSemibold,MDColor(0xCAC4D0));
    UILabel* title=MDLabel(@"BezWrite",46,UIFontWeightBold,MDColor(0xE6E0E9));title.adjustsFontSizeToFitWidth=YES;title.minimumScaleFactor=.7;
    UILabel* subtitle=MDLabel(@"Запуск Standoff 2",19,UIFontWeightRegular,MDColor(0xCAC4D0));
    UIStackView* headline=[[UIStackView alloc]initWithArrangedSubviews:@[eyebrow,title,subtitle]];headline.axis=UILayoutConstraintAxisVertical;headline.spacing=7;
    UIView* statusCard=[UIView new];statusCard.translatesAutoresizingMaskIntoConstraints=NO;statusCard.backgroundColor=MDColor(0x211F26);statusCard.layer.cornerRadius=28;
    _stageTitle=MDLabel(@"Запустить игру",18,UIFontWeightSemibold,MDColor(0xE6E0E9));
    _stageDetail=MDLabel(@"Start подготовит HUD и затем откроет Standoff 2.",14,UIFontWeightRegular,MDColor(0xCAC4D0));
    UIStackView* stageText=[[UIStackView alloc]initWithArrangedSubviews:@[_stageTitle,_stageDetail]];stageText.axis=UILayoutConstraintAxisVertical;stageText.spacing=6;stageText.translatesAutoresizingMaskIntoConstraints=NO;
    _stageIcon=[[UIImageView alloc]initWithImage:[UIImage systemImageNamed:@"arrow.up.right"]];_stageIcon.translatesAutoresizingMaskIntoConstraints=NO;_stageIcon.tintColor=MDColor(0xD0BCFF);_stageIcon.contentMode=UIViewContentModeScaleAspectFit;
    [statusCard addSubview:stageText];[statusCard addSubview:_stageIcon];
    [NSLayoutConstraint activateConstraints:@[[stageText.leadingAnchor constraintEqualToAnchor:statusCard.leadingAnchor constant:22],[stageText.topAnchor constraintEqualToAnchor:statusCard.topAnchor constant:22],
        [stageText.bottomAnchor constraintEqualToAnchor:statusCard.bottomAnchor constant:-22],[stageText.trailingAnchor constraintEqualToAnchor:_stageIcon.leadingAnchor constant:-16],
        [_stageIcon.trailingAnchor constraintEqualToAnchor:statusCard.trailingAnchor constant:-22],[_stageIcon.centerYAnchor constraintEqualToAnchor:statusCard.centerYAnchor],
        [_stageIcon.widthAnchor constraintEqualToConstant:22],[_stageIcon.heightAnchor constraintEqualToConstant:22]]];
    _start=[MDStartControl new];[_start.heightAnchor constraintEqualToConstant:80].active=YES;[_start addTarget:self action:@selector(start) forControlEvents:UIControlEventTouchUpInside];
    _menuButton=[UIButton buttonWithType:UIButtonTypeSystem];
    [_menuButton setTitle:@"Меню BezWrite" forState:UIControlStateNormal];_menuButton.tintColor=MDColor(0xD0BCFF);
    [_menuButton.heightAnchor constraintGreaterThanOrEqualToConstant:48].active=YES;
    [_menuButton addTarget:self action:@selector(openMenu) forControlEvents:UIControlEventTouchUpInside];
    _stopButton=[UIButton buttonWithType:UIButtonTypeSystem];[_stopButton setTitle:@"Остановить HUD" forState:UIControlStateNormal];
    _stopButton.tintColor=MDColor(0xD0BCFF);[_stopButton addTarget:self action:@selector(stopHUD) forControlEvents:UIControlEventTouchUpInside];
    _logsButton=[UIButton buttonWithType:UIButtonTypeSystem];[_logsButton setTitle:@"Поделиться логом" forState:UIControlStateNormal];
    _logsButton.tintColor=MDColor(0xD0BCFF);[_logsButton.heightAnchor constraintGreaterThanOrEqualToConstant:48].active=YES;
    [_logsButton addTarget:self action:@selector(shareDiagnosticLog) forControlEvents:UIControlEventTouchUpInside];
    UIStackView* main=[[UIStackView alloc]initWithArrangedSubviews:@[markRow,headline,statusCard,_start,_menuButton,_stopButton,_logsButton]];main.axis=UILayoutConstraintAxisVertical;main.spacing=28;main.translatesAutoresizingMaskIntoConstraints=NO;
    [main setCustomSpacing:38 afterView:headline];[content addSubview:main];
    _telegram=[UIButton buttonWithType:UIButtonTypeSystem];_telegram.translatesAutoresizingMaskIntoConstraints=NO;
    UIButtonConfiguration* support=[UIButtonConfiguration plainButtonConfiguration];support.title=@"Telegram";support.image=[UIImage systemImageNamed:@"paperplane"];
    support.imagePadding=8;support.baseForegroundColor=MDColor(0xD0BCFF);support.contentInsets=NSDirectionalEdgeInsetsMake(12,18,12,18);_telegram.configuration=support;
    [_telegram addTarget:self action:@selector(openTelegram) forControlEvents:UIControlEventTouchUpInside];[self.view addSubview:_telegram];
    NSString* version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"]?:@"";
    NSString* revision=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"]?:@"";
    UILabel* build=MDLabel([NSString stringWithFormat:@"BezWrite · %@ (%@)",version,revision],12,UIFontWeightRegular,MDColor(0x938F99));[self.view addSubview:build];
    [NSLayoutConstraint activateConstraints:@[[scroll.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor],[scroll.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor],
        [scroll.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor],[scroll.bottomAnchor constraintEqualToAnchor:_telegram.topAnchor constant:-8],
        [content.leadingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.leadingAnchor],[content.trailingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.trailingAnchor],
        [content.topAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.topAnchor],[content.bottomAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.bottomAnchor],
        [content.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor],[content.heightAnchor constraintGreaterThanOrEqualToAnchor:scroll.frameLayoutGuide.heightAnchor],
        [main.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:28],[main.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-28],
        [main.topAnchor constraintGreaterThanOrEqualToAnchor:content.topAnchor constant:32],[main.bottomAnchor constraintLessThanOrEqualToAnchor:content.bottomAnchor constant:-32],
        [main.centerYAnchor constraintEqualToAnchor:content.centerYAnchor],[_telegram.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],
        [_telegram.heightAnchor constraintGreaterThanOrEqualToConstant:48],[_telegram.bottomAnchor constraintEqualToAnchor:build.topAnchor constant:-2],
        [build.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],[build.bottomAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.bottomAnchor constant:-12]]];
    NSLayoutConstraint* height=[content.heightAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.heightAnchor];height.priority=UILayoutPriorityDefaultLow;height.active=YES;
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(resignActive) name:UIApplicationWillResignActiveNotification object:nil];
}
- (void)openTelegram {[UIApplication.sharedApplication openURL:[NSURL URLWithString:@"https://t.me/gotovoid"] options:@{} completionHandler:nil];}
- (void)setBusy:(BOOL)busy {[_start setBusy:busy];_telegram.enabled=!busy;_menuButton.enabled=!busy;_stopButton.enabled=!busy;_logsButton.enabled=!busy;}
- (void)shareDiagnosticLog {
    if(!_visible||self.presentedViewController||_launchPending||!_logsButton.enabled)return;
    _exportPending=YES;_logsButton.enabled=NO;[_logsButton setTitle:@"Сохраняем лог…" forState:UIControlStateNormal];
    BWDiagnosticEvent(@"export.request",@"User requested a diagnostic snapshot");
    __weak BWLoaderViewController* weakSelf=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        NSError* error=nil;NSURL* url=BWDiagnosticsSnapshot(&error);
        dispatch_async(dispatch_get_main_queue(),^{
            BWLoaderViewController* owner=weakSelf;if(!owner)return;owner->_exportPending=NO;owner->_logsButton.enabled=YES;
            [owner->_logsButton setTitle:@"Поделиться логом" forState:UIControlStateNormal];
            if(!owner->_visible||owner.presentedViewController||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
            if(!url) {
                UIAlertController* alert=[UIAlertController alertControllerWithTitle:@"Не удалось сохранить лог" message:error.localizedDescription?:@"Каталог экспорта недоступен" preferredStyle:UIAlertControllerStyleAlert];
                [alert addAction:[UIAlertAction actionWithTitle:@"Закрыть" style:UIAlertActionStyleCancel handler:nil]];
                [owner presentViewController:alert animated:YES completion:nil];return;
            }
            UIActivityViewController* share=[[UIActivityViewController alloc]initWithActivityItems:@[url] applicationActivities:nil];
            share.popoverPresentationController.sourceView=owner->_logsButton;share.popoverPresentationController.sourceRect=owner->_logsButton.bounds;
            [owner presentViewController:share animated:YES completion:nil];
        });
    });
}
- (void)resetPresentation {
    [self setBusy:NO];_stageTitle.text=@"Запустить игру";_stageDetail.text=@"Start подготовит HUD и затем откроет Standoff 2.";
    _stageDetail.textColor=MDColor(0xCAC4D0);_stageIcon.image=[UIImage systemImageNamed:@"arrow.up.right"];_stageIcon.tintColor=MDColor(0xD0BCFF);
}
- (void)startupFailed:(NSString*)reason {
    BWDiagnosticEvent(@"loader.failed",reason);
    _flow.fail(reason.UTF8String?:"Startup failed");[self setBusy:NO];_stageTitle.text=@"Не удалось запустить";_stageDetail.text=reason;
    _stageDetail.textColor=MDColor(0xF2B8B5);_stageIcon.image=[UIImage systemImageNamed:@"exclamationmark.circle"];_stageIcon.tintColor=MDColor(0xF2B8B5);
    UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification,reason);
}
- (void)stopHUD {
    BWStopHUD();_hudFlow.reset();_stageTitle.text=@"Остановка HUD";_stageDetail.text=@"Запрос остановки отправлен.";
}
- (void)start {
    if(!_visible||self.presentedViewController||_launchPending||_exportPending||_flow.busy()||!_hudFlow.begin())return;
    BWDiagnosticEvent(@"loader.start",@"Start pressed");
    NSURL* game=[NSURL URLWithString:@"standoff2://"];
    if(![UIApplication.sharedApplication canOpenURL:game]){
        _hudFlow.fail("Игра недоступна");_stageTitle.text=@"Игра недоступна";
        _stageDetail.text=@"iOS не нашла установленный Standoff 2.";_stageDetail.textColor=MDColor(0xF2B8B5);return;
    }
    _launchPending=YES;[self setBusy:YES];_stageTitle.text=@"Запускаем HUD";
    _stageDetail.text=@"Ожидаем готовности окна и чтения.";_stageDetail.textColor=MDColor(0xCAC4D0);
    const NSUInteger epoch=++_startEpoch;__weak BWLoaderViewController* weakSelf=self;
    BWStartHUD(^(BOOL ready,NSString* message){
        BWDiagnosticEvent(ready?@"loader.hud-ready":@"loader.hud-failed",message);
        BWLoaderViewController* owner=weakSelf;
        if(!owner||owner->_startEpoch!=epoch)return;
        if(!ready||!owner->_visible){
            BWStopHUD();owner->_hudFlow.fail(message.UTF8String?:"HUD startup failed");owner->_launchPending=NO;[owner setBusy:NO];
            owner->_stageTitle.text=@"HUD не запущен";owner->_stageDetail.text=message;owner->_stageDetail.textColor=MDColor(0xF2B8B5);return;
        }
        if(!owner->_hudFlow.hostReady()||!owner->_hudFlow.mayOpenGame())return;
        owner->_stageTitle.text=@"HUD подготовлен";owner->_stageDetail.text=@"Открываем Standoff 2. Подключение проверяется в HUD.";
        [UIApplication.sharedApplication openURL:game options:@{} completionHandler:^(BOOL success){
            BWDiagnosticEvent(@"loader.open-game",success?@"accepted":@"rejected");
            dispatch_async(dispatch_get_main_queue(),^{
                BWLoaderViewController* current=weakSelf;if(!current||current->_startEpoch!=epoch)return;
                if(!current->_hudFlow.gameOpened(success))return;
                current->_launchPending=NO;[current setBusy:NO];
                if(!success)BWStopHUD();
                current->_stageTitle.text=success?@"Ожидаем игру":@"Не удалось открыть игру";
                current->_stageDetail.text=success?@"HUD подготовлен. Статус чтения показан поверх игры.":@"iOS отклонила открытие Standoff 2. HUD остановлен.";
                current->_stageDetail.textColor=MDColor(success?0xCAC4D0:0xF2B8B5);
            });
        }];
    });
}
- (void)openMenu {
    if(!_visible||self.presentedViewController||_launchPending||_exportPending||!_flow.begin())return;
    BWDiagnosticEvent(@"loader.menu",@"Preparing menu resources");
    [self setBusy:YES];_stageTitle.text=@"Проверка ресурсов";_stageDetail.text=@"Подготовка к запуску.";_stageDetail.textColor=MDColor(0xCAC4D0);
    _stageIcon.image=[UIImage systemImageNamed:@"ellipsis"];_stageIcon.tintColor=MDColor(0xD0BCFF);
    const NSUInteger epoch=++_startEpoch;NSURL* resource=[NSBundle.mainBundle URLForResource:@"recovered-remaster" withExtension:@"json"];
    __weak BWLoaderViewController* weakSelf=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
        NSString* failure=nil;NSNumber* size=nil;NSError* error=nil;
        if(!resource||![resource getResourceValue:&size forKey:NSURLFileSizeKey error:&error]||!size||size.unsignedLongLongValue>1024*1024)failure=@"Встроенный профиль отсутствует или повреждён.";
        NSData* data=failure?nil:[NSData dataWithContentsOfURL:resource options:0 error:&error];
        if(!failure&&(!data||error))failure=@"Не удалось прочитать данные приложения.";
        if(!failure){std::string reason;if(!bezwrite::loadProfile(data,reason))failure=[NSString stringWithUTF8String:reason.c_str()]?:@"Ошибка встроенного профиля.";}
        dispatch_async(dispatch_get_main_queue(),^{
            BWLoaderViewController* owner=weakSelf;if(!owner||owner->_startEpoch!=epoch||!owner->_flow.busy())return;
            if(failure){[owner startupFailed:failure];return;}
            if(!owner->_flow.resourcesReady())return;
            owner->_stageTitle.text=@"Подготовка меню";owner->_stageDetail.text=@"Открываем BezWrite.";
            dispatch_async(dispatch_get_main_queue(),^{
                BWLoaderViewController* current=weakSelf;if(!current||current->_startEpoch!=epoch||!current->_flow.busy())return;
                BezWriteViewController* menu=[BezWriteViewController new];menu.modalPresentationStyle=UIModalPresentationFullScreen;[menu loadViewIfNeeded];
                if(!menu.isReady){[current startupFailed:menu.startupError?:@"Не удалось подготовить графику."];return;}
                if(!current->_flow.menuReady())return;
                [current setBusy:NO];current->_stageTitle.text=@"Меню готово";current->_stageDetail.text=@"Открываем BezWrite.";
                [current presentViewController:menu animated:!UIAccessibilityIsReduceMotionEnabled() completion:nil];
            });
        });
    });
}
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];_visible=YES;
    if(!_flow.busy()&&!_launchPending&&_flow.stage()!=bezwrite::StartupStage::Idle){_flow.reset();[self resetPresentation];}
    if(@available(iOS 16.0,*)){
        [self setNeedsUpdateOfSupportedInterfaceOrientations];UIWindowScene* scene=self.view.window.windowScene;
        if(scene)[scene requestGeometryUpdateWithPreferences:[[UIWindowSceneGeometryPreferencesIOS alloc]initWithInterfaceOrientations:UIInterfaceOrientationMaskPortrait] errorHandler:^(NSError* error){}];
        else [UIViewController attemptRotationToDeviceOrientation];
    }else [UIViewController attemptRotationToDeviceOrientation];
}
- (void)viewWillDisappear:(BOOL)animated{[super viewWillDisappear:animated];_visible=NO;[_start.activity setRunning:NO];}
- (void)resignActive {
    if(_launchPending&&_hudFlow.busy()&&!_hudFlow.mayOpenGame()){
        ++_startEpoch;_launchPending=NO;_hudFlow.reset();BWStopHUD();[self setBusy:NO];
        _stageTitle.text=@"Запуск отменён";_stageDetail.text=@"Приложение потеряло активность до готовности HUD.";
    }
    [_start.activity setRunning:NO];
    if(_flow.busy()){++_startEpoch;_flow.reset();[self resetPresentation];}
}
- (void)dealloc{[NSNotificationCenter.defaultCenter removeObserver:self];}
@end

