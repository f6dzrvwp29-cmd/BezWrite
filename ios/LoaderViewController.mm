#import "LoaderViewController.h"
#import "Diagnostics.h"
#import "AppearanceStore.hpp"
#include "EquipmentFontData.hpp"
#import <CoreText/CoreText.h>
#import "BezWriteViewController.h"
#import "HUDHost.h"
#include "HUDLaunchFlow.hpp"
#import "ProfileLoader.hpp"
#import <QuartzCore/QuartzCore.h>
#include "StartupFlow.hpp"
#include <cmath>

namespace {
bezwrite::Appearance loaderAppearance;
bool loaderSystemLight=false;
UIColor* MDRawColor(unsigned rgb,CGFloat alpha=1){return [UIColor colorWithRed:((rgb>>16)&255)/255.0 green:((rgb>>8)&255)/255.0 blue:(rgb&255)/255.0 alpha:alpha];}
UIColor* MDColor(unsigned rgb,CGFloat alpha=1){
    const auto p=bezwrite::appearancePalette(loaderAppearance,loaderSystemLight);
    switch(rgb){
    case 0x141218:rgb=p.background;break;
    case 0x211F26:rgb=p.surface;alpha*=loaderAppearance.opacity;break;
    case 0xEADDFF:rgb=p.elevated;break;
    case 0xD0BCFF:case 0xBFA6F3:rgb=p.accent;break;
    case 0x381E72:case 0x21005D:rgb=p.onAccent;break;
    case 0xE6E0E9:rgb=p.text;break;
    case 0xCAC4D0:case 0x938F99:rgb=p.secondary;break;
    case 0xF2B8B5:rgb=p.error;break;
    }
    return MDRawColor(rgb,alpha);
}
bool MDReduceMotion(){return loaderAppearance.reduceMotion||UIAccessibilityIsReduceMotionEnabled();}
UIFont* MDEquipmentFont(CGFloat size){
    static NSString* name;static dispatch_once_t once;
    dispatch_once(&once,^{
        CFDataRef data=CFDataCreate(kCFAllocatorDefault,bezwrite::artwork::equipmentFont,sizeof(bezwrite::artwork::equipmentFont));
        if(!data)return;
        CGDataProviderRef provider=CGDataProviderCreateWithCFData(data);
        if(!provider){CFRelease(data);return;}
        CGFontRef font=CGFontCreateWithDataProvider(provider);
        if(font){CTFontManagerRegisterGraphicsFont(font,nullptr);name=CFBridgingRelease(CGFontCopyPostScriptName(font));CGFontRelease(font);}
        CGDataProviderRelease(provider);CFRelease(data);
    });
    return name?[UIFont fontWithName:name size:size]:nil;
}
UIFont* MDFont(CGFloat size,UIFontWeight weight){
    UIFont* base=[UIFont systemFontOfSize:size weight:weight];
    return [[UIFontMetrics defaultMetrics] scaledFontForFont:base];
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

@interface MDThemeLabel:UILabel
@property(nonatomic)unsigned sourceRGB;
@end
@implementation MDThemeLabel
@end
@interface MDPanel:UIView
@end
@implementation MDPanel
@end
namespace {
UILabel* MDLabel(NSString* text,CGFloat size,UIFontWeight weight,UIColor* color){
    MDThemeLabel* label=[MDThemeLabel new];label.translatesAutoresizingMaskIntoConstraints=NO;label.text=text;label.font=MDFont(size,weight);label.textColor=color;label.numberOfLines=0;label.adjustsFontForContentSizeCategory=YES;
    label.sourceRGB=0xCAC4D0;return label;
}
UILabel* MDText(NSString* text,CGFloat size,UIFontWeight weight,unsigned rgb){
    MDThemeLabel* label=(MDThemeLabel*)MDLabel(text,size,weight,MDColor(rgb));label.sourceRGB=rgb;return label;
}
void MDSetLabelColor(UILabel* label,unsigned rgb){if([label isKindOfClass:MDThemeLabel.class])((MDThemeLabel*)label).sourceRGB=rgb;label.textColor=MDColor(rgb);}
void MDSetButtonTitle(UIButton* button,NSString* title){if(button.configuration){UIButtonConfiguration* config=[button.configuration copy];config.title=title;button.configuration=config;}else [button setTitle:title forState:UIControlStateNormal];}
UIStackView* MDColumn(NSArray<UIView*>* views,CGFloat spacing){UIStackView* stack=[[UIStackView alloc]initWithArrangedSubviews:views];stack.axis=UILayoutConstraintAxisVertical;stack.spacing=spacing;stack.translatesAutoresizingMaskIntoConstraints=NO;return stack;}
UIView* MDCard(NSArray<UIView*>* views){MDPanel* card=[MDPanel new];card.translatesAutoresizingMaskIntoConstraints=NO;card.layer.cornerRadius=22;UIStackView* stack=MDColumn(views,14);[card addSubview:stack];[NSLayoutConstraint activateConstraints:@[[stack.leadingAnchor constraintEqualToAnchor:card.leadingAnchor constant:20],[stack.trailingAnchor constraintEqualToAnchor:card.trailingAnchor constant:-20],[stack.topAnchor constraintEqualToAnchor:card.topAnchor constant:20],[stack.bottomAnchor constraintEqualToAnchor:card.bottomAnchor constant:-20]]];return card;}
UILabel* MDWeapon(NSString* glyph,CGFloat size){UILabel* label=MDText(glyph,size,UIFontWeightRegular,0xD0BCFF);UIFont* font=MDEquipmentFont(size);label.font=font?:MDFont(size,UIFontWeightBold);if(!font)label.text=@"BW";label.textAlignment=NSTextAlignmentCenter;label.numberOfLines=1;label.adjustsFontSizeToFitWidth=YES;label.minimumScaleFactor=.35;return label;}
void MDApplyTheme(UIView* view){
    if([view isKindOfClass:MDThemeLabel.class])((UILabel*)view).textColor=MDColor(((MDThemeLabel*)view).sourceRGB);
    if([view isKindOfClass:MDPanel.class]){view.backgroundColor=MDColor(0x211F26);view.layer.borderWidth=.5;view.layer.borderColor=MDRawColor(bezwrite::appearancePalette(loaderAppearance,loaderSystemLight).border,.6).CGColor;}
    if([view isKindOfClass:UIButton.class]){UIButton* button=(UIButton*)view;button.tintColor=MDColor(0xD0BCFF);if(button.configuration){UIButtonConfiguration* config=[button.configuration copy];config.baseForegroundColor=MDColor(0xD0BCFF);button.configuration=config;}}
    if([view isKindOfClass:UISegmentedControl.class]){UISegmentedControl* control=(UISegmentedControl*)view;control.selectedSegmentTintColor=MDColor(0xEADDFF);control.backgroundColor=MDColor(0x211F26);[control setTitleTextAttributes:@{NSForegroundColorAttributeName:MDColor(0xCAC4D0),NSFontAttributeName:[UIFont systemFontOfSize:12 weight:UIFontWeightMedium]} forState:UIControlStateNormal];[control setTitleTextAttributes:@{NSForegroundColorAttributeName:MDColor(0xD0BCFF),NSFontAttributeName:[UIFont systemFontOfSize:12 weight:UIFontWeightSemibold]} forState:UIControlStateSelected];}
    if([view isKindOfClass:UISwitch.class])((UISwitch*)view).onTintColor=MDColor(0xD0BCFF);
    if([view isKindOfClass:UISlider.class]){((UISlider*)view).minimumTrackTintColor=MDColor(0xD0BCFF);((UISlider*)view).maximumTrackTintColor=MDColor(0xEADDFF);}
    for(UIView* child in view.subviews)MDApplyTheme(child);
    [view setNeedsDisplay];
}
}

@interface MDLaunchBackdrop:UIView
@end
@implementation MDLaunchBackdrop
- (void)drawRect:(CGRect)rect {
    [MDColor(0x141218) setFill];UIRectFill(self.bounds);
    const CGFloat w=self.bounds.size.width,h=self.bounds.size.height;
    [MDColor(0xD0BCFF,.065) setFill];[[UIBezierPath bezierPathWithOvalInRect:CGRectMake(w-210,-80,370,370)] fill];
    [MDColor(0xD0BCFF,.025) setFill];[[UIBezierPath bezierPathWithOvalInRect:CGRectMake(-180,h-300,420,420)] fill];
    UIBezierPath* grid=[UIBezierPath bezierPath];grid.lineWidth=.5;
    for(CGFloat x=0;x<w;x+=44){[grid moveToPoint:CGPointMake(x,0)];[grid addLineToPoint:CGPointMake(x,h)];}
    for(CGFloat y=0;y<h;y+=44){[grid moveToPoint:CGPointMake(0,y)];[grid addLineToPoint:CGPointMake(w,y)];}
    [MDRawColor(bezwrite::appearancePalette(loaderAppearance,loaderSystemLight).border,.12) setStroke];[grid stroke];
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
    if(running&&!MDReduceMotion()){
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
- (void)refreshTheme;
@end
@implementation MDStartControl
- (instancetype)initWithFrame:(CGRect)frame {
    self=[super initWithFrame:frame];if(!self)return nil;
    self.translatesAutoresizingMaskIntoConstraints=NO;self.backgroundColor=MDColor(0xD0BCFF);self.layer.cornerRadius=22;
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
    const BOOL reduce=MDReduceMotion();
    [UIView animateWithDuration:reduce?0:.32 delay:0 usingSpringWithDamping:.65 initialSpringVelocity:.4 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction animations:^{
        self.transform=highlighted?CGAffineTransformMakeScale(.965,.965):CGAffineTransformIdentity;
        self.backgroundColor=MDColor(highlighted?0xBFA6F3:0xD0BCFF);
    } completion:nil];
}
- (void)refreshTheme {self.backgroundColor=MDColor(0xD0BCFF);self.caption.textColor=MDColor(0x381E72);self.play.tintColor=MDColor(0x381E72);self.activity.glyph.fillColor=MDColor(0x381E72).CGColor;}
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
    bezwrite::Appearance _appearance;
    UISegmentedControl* _tabs;
    UIScrollView* _launchScroll;UIScrollView* _themeScroll;
    UISegmentedControl* _themePalette;UISegmentedControl* _themeMode;
    UISwitch* _themeContrast;UISwitch* _themeMotion;
    UISlider* _themeOpacity;UILabel* _themeOpacityValue;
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
- (UIStatusBarStyle)preferredStatusBarStyle{return bezwrite::appearancePalette(_appearance,self.traitCollection.userInterfaceStyle==UIUserInterfaceStyleLight).light?UIStatusBarStyleDarkContent:UIStatusBarStyleLightContent;}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations{return UIInterfaceOrientationMaskPortrait;}
- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation{return UIInterfaceOrientationPortrait;}
- (void)mountStack:(UIStackView*)stack inScroll:(UIScrollView*)scroll {
    [scroll addSubview:stack];
    [NSLayoutConstraint activateConstraints:@[[stack.leadingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.leadingAnchor constant:22],[stack.trailingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.trailingAnchor constant:-22],[stack.topAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.topAnchor constant:8],[stack.bottomAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.bottomAnchor constant:-24],[stack.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor constant:-44]]];
}
- (void)viewDidLoad {
    [super viewDidLoad];_appearance=bezwrite::loadAppearance();loaderAppearance=_appearance;
    _backdrop=[MDLaunchBackdrop new];_backdrop.frame=self.view.bounds;_backdrop.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;[self.view addSubview:_backdrop];
    UIImageView* mark=[[UIImageView alloc]initWithImage:[UIImage imageNamed:@"LoaderIcon"]];mark.translatesAutoresizingMaskIntoConstraints=NO;mark.contentMode=UIViewContentModeScaleAspectFit;mark.layer.cornerRadius=14;mark.layer.cornerCurve=kCACornerCurveContinuous;mark.clipsToBounds=YES;[mark.widthAnchor constraintEqualToConstant:56].active=YES;[mark.heightAnchor constraintEqualToConstant:56].active=YES;
    UILabel* brand=MDText(@"BezWrite",26,UIFontWeightBold,0xE6E0E9);
    NSString* version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"]?:@"";
    NSString* revision=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"]?:@"";
    UILabel* build=MDText([NSString stringWithFormat:@"CONTROL HUB  /  %@ (%@)",version,revision],10,UIFontWeightSemibold,0x938F99);
    UIStackView* header=[[UIStackView alloc]initWithArrangedSubviews:@[mark,MDColumn(@[brand,build],3)]];header.spacing=14;header.alignment=UIStackViewAlignmentCenter;header.translatesAutoresizingMaskIntoConstraints=NO;[self.view addSubview:header];
    _tabs=[[UISegmentedControl alloc]initWithItems:@[@"Запуск",@"Оформление"]];_tabs.selectedSegmentIndex=0;_tabs.translatesAutoresizingMaskIntoConstraints=NO;[_tabs addTarget:self action:@selector(switchTab) forControlEvents:UIControlEventValueChanged];[self.view addSubview:_tabs];
    _launchScroll=[UIScrollView new];_themeScroll=[UIScrollView new];
    for(UIScrollView* scroll in @[_launchScroll,_themeScroll]){scroll.translatesAutoresizingMaskIntoConstraints=NO;scroll.showsVerticalScrollIndicator=NO;scroll.alwaysBounceVertical=YES;[self.view addSubview:scroll];}
    _themeScroll.hidden=YES;
    _telegram=[UIButton buttonWithType:UIButtonTypeSystem];_telegram.translatesAutoresizingMaskIntoConstraints=NO;
    UIButtonConfiguration* support=[UIButtonConfiguration plainButtonConfiguration];support.title=@"@BezWrite";support.image=[UIImage systemImageNamed:@"paperplane"];
    support.imagePadding=7;support.contentInsets=NSDirectionalEdgeInsetsMake(8,16,8,16);_telegram.configuration=support;[_telegram addTarget:self action:@selector(openTelegram) forControlEvents:UIControlEventTouchUpInside];[self.view addSubview:_telegram];
    [NSLayoutConstraint activateConstraints:@[[header.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor constant:22],[header.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-22],[header.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor constant:16],[header.heightAnchor constraintGreaterThanOrEqualToConstant:56],[_tabs.leadingAnchor constraintEqualToAnchor:header.leadingAnchor],[_tabs.trailingAnchor constraintEqualToAnchor:header.trailingAnchor],[_tabs.topAnchor constraintEqualToAnchor:header.bottomAnchor constant:18],[_tabs.heightAnchor constraintEqualToConstant:42],[_telegram.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],[_telegram.bottomAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.bottomAnchor constant:-6]]];
    for(UIScrollView* scroll in @[_launchScroll,_themeScroll])[NSLayoutConstraint activateConstraints:@[[scroll.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor],[scroll.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor],[scroll.topAnchor constraintEqualToAnchor:_tabs.bottomAnchor constant:12],[scroll.bottomAnchor constraintEqualToAnchor:_telegram.topAnchor constant:-4]]];

    UIStackView* equipment=[[UIStackView alloc]initWithArrangedSubviews:@[MDWeapon(@"W",36),MDWeapon(@"Z",36),MDWeapon(@"A",36)]];equipment.distribution=UIStackViewDistributionFillEqually;equipment.spacing=16;[equipment.heightAnchor constraintEqualToConstant:48].active=YES;
    UIView* hero=MDCard(@[MDText(@"ТВОЯ ПАНЕЛЬ УПРАВЛЕНИЯ",10,UIFontWeightSemibold,0xD0BCFF),MDText(@"Готов к запуску",30,UIFontWeightBold,0xE6E0E9),MDText(@"Standoff 2 · HUD и меню в одном месте",14,UIFontWeightRegular,0xCAC4D0),equipment]);
    _stageTitle=MDText(@"Запустить игру",17,UIFontWeightSemibold,0xE6E0E9);
    _stageDetail=MDText(@"Start подготовит HUD и затем откроет Standoff 2.",13,UIFontWeightRegular,0xCAC4D0);_stageDetail.numberOfLines=5;
    _stageIcon=[[UIImageView alloc]initWithImage:[UIImage systemImageNamed:@"arrow.up.right.circle"]];_stageIcon.translatesAutoresizingMaskIntoConstraints=NO;_stageIcon.contentMode=UIViewContentModeScaleAspectFit;[_stageIcon.widthAnchor constraintEqualToConstant:25].active=YES;[_stageIcon.heightAnchor constraintEqualToConstant:25].active=YES;
    UIStackView* status=[[UIStackView alloc]initWithArrangedSubviews:@[MDColumn(@[_stageTitle,_stageDetail],7),_stageIcon]];status.spacing=16;status.alignment=UIStackViewAlignmentCenter;
    UIView* statusCard=MDCard(@[status]);
    _start=[MDStartControl new];[_start.heightAnchor constraintEqualToConstant:64].active=YES;[_start addTarget:self action:@selector(start) forControlEvents:UIControlEventTouchUpInside];
    _menuButton=[self actionButton:@"Меню BezWrite" symbol:@"slider.horizontal.3" action:@selector(openMenu)];
    _stopButton=[self actionButton:@"Остановить HUD" symbol:@"stop.circle" action:@selector(stopHUD)];
    _logsButton=[self actionButton:@"Поделиться логом" symbol:@"doc.text.magnifyingglass" action:@selector(shareDiagnosticLog)];
    UIStackView* actions=MDColumn(@[_menuButton,_stopButton,_logsButton],5);
    [self mountStack:MDColumn(@[hero,statusCard,_start,MDCard(@[actions])],16) inScroll:_launchScroll];

    _themePalette=[[UISegmentedControl alloc]initWithItems:@[@"Лёд",@"Лиловый",@"Мята",@"Янтарь",@"Графит"]];_themePalette.selectedSegmentIndex=_appearance.palette;_themePalette.apportionsSegmentWidthsByContent=YES;
    _themeMode=[[UISegmentedControl alloc]initWithItems:@[@"Тёмная",@"Светлая",@"Системная"]];_themeMode.selectedSegmentIndex=_appearance.mode;
    for(UISegmentedControl* control in @[_themePalette,_themeMode]){[control.heightAnchor constraintEqualToConstant:40].active=YES;[control addTarget:self action:@selector(themeChanged) forControlEvents:UIControlEventValueChanged];}
    _themeContrast=[UISwitch new];_themeContrast.on=_appearance.highContrast;[_themeContrast addTarget:self action:@selector(themeChanged) forControlEvents:UIControlEventValueChanged];
    _themeMotion=[UISwitch new];_themeMotion.on=_appearance.reduceMotion;[_themeMotion addTarget:self action:@selector(themeChanged) forControlEvents:UIControlEventValueChanged];
    _themeOpacity=[UISlider new];_themeOpacity.minimumValue=.7;_themeOpacity.maximumValue=1;_themeOpacity.value=_appearance.opacity;_themeOpacity.continuous=NO;[_themeOpacity addTarget:self action:@selector(themeChanged) forControlEvents:UIControlEventValueChanged];
    _themeOpacityValue=MDText(@"",13,UIFontWeightSemibold,0xD0BCFF);
    UIStackView* opacityRow=[[UIStackView alloc]initWithArrangedSubviews:@[MDText(@"Плотность панелей",14,UIFontWeightMedium,0xE6E0E9),_themeOpacityValue]];opacityRow.distribution=UIStackViewDistributionEqualSpacing;
    UIView* preview=MDCard(@[MDText(@"ПРЕДПРОСМОТР",10,UIFontWeightSemibold,0xD0BCFF),MDWeapon(@"Z",46),MDText(@"Твой цвет. Чистый интерфейс.",20,UIFontWeightSemibold,0xE6E0E9),MDText(@"Тема лоадера и игрового меню",13,UIFontWeightRegular,0xCAC4D0)]);
    UIView* palettes=MDCard(@[MDText(@"Акцент",16,UIFontWeightSemibold,0xE6E0E9),_themePalette,MDText(@"Режим",16,UIFontWeightSemibold,0xE6E0E9),_themeMode]);
    UIView* options=MDCard(@[[self settingRow:@"Повышенный контраст" control:_themeContrast],[self settingRow:@"Меньше анимаций" control:_themeMotion],opacityRow,_themeOpacity]);
    UIButton* reset=[self actionButton:@"Сбросить оформление" symbol:@"arrow.counterclockwise" action:@selector(resetTheme)];
    [self mountStack:MDColumn(@[preview,palettes,options,MDText(@"Лоадер обновляется сразу. Перезапусти HUD, чтобы применить тему к его меню.",12,UIFontWeightRegular,0x938F99),reset],16) inScroll:_themeScroll];
    [self applyAppearance];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(resignActive) name:UIApplicationWillResignActiveNotification object:nil];
}
- (UIButton*)actionButton:(NSString*)title symbol:(NSString*)symbol action:(SEL)action {
    UIButton* button=[UIButton buttonWithType:UIButtonTypeSystem];
    UIButtonConfiguration* config=[UIButtonConfiguration plainButtonConfiguration];config.title=title;config.image=[UIImage systemImageNamed:symbol];config.imagePadding=10;config.contentInsets=NSDirectionalEdgeInsetsMake(12,10,12,10);button.configuration=config;
    button.contentHorizontalAlignment=UIControlContentHorizontalAlignmentLeading;[button.heightAnchor constraintGreaterThanOrEqualToConstant:48].active=YES;[button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];return button;
}
- (UIView*)settingRow:(NSString*)title control:(UIView*)control {
    UILabel* label=MDText(title,14,UIFontWeightMedium,0xE6E0E9);[label setContentCompressionResistancePriority:UILayoutPriorityDefaultLow forAxis:UILayoutConstraintAxisHorizontal];
    UIStackView* row=[[UIStackView alloc]initWithArrangedSubviews:@[label,control]];row.spacing=12;row.alignment=UIStackViewAlignmentCenter;return row;
}
- (void)switchTab {_launchScroll.hidden=_tabs.selectedSegmentIndex!=0;_themeScroll.hidden=_tabs.selectedSegmentIndex!=1;}
- (void)applyAppearance {
    loaderAppearance=_appearance;
    UIUserInterfaceStyle style=_appearance.mode==2?UIUserInterfaceStyleUnspecified:_appearance.mode==1?UIUserInterfaceStyleLight:UIUserInterfaceStyleDark;
    if(self.overrideUserInterfaceStyle!=style)self.overrideUserInterfaceStyle=style;
    loaderSystemLight=self.traitCollection.userInterfaceStyle==UIUserInterfaceStyleLight;
    MDApplyTheme(self.view);[_start refreshTheme];
    _stageIcon.tintColor=MDColor(((MDThemeLabel*)_stageDetail).sourceRGB==0xF2B8B5?0xF2B8B5:0xD0BCFF);
    _themeOpacityValue.text=[NSString stringWithFormat:@"%.0f%%",_appearance.opacity*100];
    [self setNeedsStatusBarAppearanceUpdate];
}
- (void)themeChanged {
    _appearance.palette=int(_themePalette.selectedSegmentIndex);_appearance.mode=int(_themeMode.selectedSegmentIndex);_appearance.opacity=_themeOpacity.value;_appearance.highContrast=_themeContrast.on;_appearance.reduceMotion=_themeMotion.on;
    NSError* error=nil;
    if(!bezwrite::saveAppearance(_appearance,nil,&error)) {
        UIAlertController* alert=[UIAlertController alertControllerWithTitle:@"Не удалось сохранить тему" message:error.localizedDescription preferredStyle:UIAlertControllerStyleAlert];[alert addAction:[UIAlertAction actionWithTitle:@"Закрыть" style:UIAlertActionStyleCancel handler:nil]];[self presentViewController:alert animated:YES completion:nil];
    }
    [self applyAppearance];
}
- (void)resetTheme {
    _appearance={};_themePalette.selectedSegmentIndex=_appearance.palette;_themeMode.selectedSegmentIndex=_appearance.mode;_themeOpacity.value=_appearance.opacity;_themeContrast.on=_appearance.highContrast;_themeMotion.on=_appearance.reduceMotion;[self themeChanged];
}
- (void)traitCollectionDidChange:(UITraitCollection*)previous {
    [super traitCollectionDidChange:previous];if([self.traitCollection hasDifferentColorAppearanceComparedToTraitCollection:previous]&&_backdrop)[self applyAppearance];
}

- (void)openTelegram {[UIApplication.sharedApplication openURL:[NSURL URLWithString:@"https://t.me/BezWrite"] options:@{} completionHandler:nil];}
- (void)setBusy:(BOOL)busy {[_start setBusy:busy];_telegram.enabled=!busy;_menuButton.enabled=!busy;_stopButton.enabled=!busy;_logsButton.enabled=!busy;_tabs.enabled=!busy&&!_exportPending;}
- (void)shareDiagnosticLog {
    if(!_visible||self.presentedViewController||_launchPending||!_logsButton.enabled)return;
    _exportPending=YES;_tabs.enabled=NO;_logsButton.enabled=NO;MDSetButtonTitle(_logsButton,@"Сохраняем лог…");
    BWDiagnosticEvent(@"export.request",@"User requested a diagnostic snapshot");
    __weak BWLoaderViewController* weakSelf=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        NSError* error=nil;NSURL* url=BWDiagnosticsSnapshot(&error);
        dispatch_async(dispatch_get_main_queue(),^{
            BWLoaderViewController* owner=weakSelf;if(!owner)return;owner->_exportPending=NO;owner->_tabs.enabled=YES;owner->_logsButton.enabled=YES;
            MDSetButtonTitle(owner->_logsButton,@"Поделиться логом");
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
    MDSetLabelColor(_stageDetail,0xCAC4D0);_stageIcon.image=[UIImage systemImageNamed:@"arrow.up.right"];_stageIcon.tintColor=MDColor(0xD0BCFF);
}
- (void)startupFailed:(NSString*)reason {
    BWDiagnosticEvent(@"loader.failed",reason);
    _flow.fail(reason.UTF8String?:"Startup failed");[self setBusy:NO];_stageTitle.text=@"Не удалось запустить";_stageDetail.text=reason;
    MDSetLabelColor(_stageDetail,0xF2B8B5);_stageIcon.image=[UIImage systemImageNamed:@"exclamationmark.circle"];_stageIcon.tintColor=MDColor(0xF2B8B5);
    UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification,reason);
}
- (void)stopHUD {
    BWStopHUD();_hudFlow.reset();_stageTitle.text=@"Остановка HUD";_stageDetail.text=@"Запрос остановки отправлен.";MDSetLabelColor(_stageDetail,0xCAC4D0);_stageIcon.image=[UIImage systemImageNamed:@"stop.circle"];_stageIcon.tintColor=MDColor(0xD0BCFF);
}
- (void)start {
    if(!_visible||self.presentedViewController||_launchPending||_exportPending||_flow.busy()||!_hudFlow.begin())return;
    BWDiagnosticEvent(@"loader.start",@"Start pressed");
    NSURL* game=[NSURL URLWithString:@"standoff2://"];
    if(![UIApplication.sharedApplication canOpenURL:game]){
        _hudFlow.fail("Игра недоступна");_stageTitle.text=@"Игра недоступна";
        _stageDetail.text=@"iOS не нашла установленный Standoff 2.";MDSetLabelColor(_stageDetail,0xF2B8B5);_stageIcon.image=[UIImage systemImageNamed:@"exclamationmark.circle"];_stageIcon.tintColor=MDColor(0xF2B8B5);return;
    }
    _launchPending=YES;[self setBusy:YES];_stageTitle.text=@"Запускаем HUD";
    _stageDetail.text=@"Ожидаем готовности окна и чтения.";MDSetLabelColor(_stageDetail,0xCAC4D0);
    const NSUInteger epoch=++_startEpoch;__weak BWLoaderViewController* weakSelf=self;
    BWStartHUD(^(BOOL ready,NSString* message){
        BWDiagnosticEvent(ready?@"loader.hud-ready":@"loader.hud-failed",message);
        BWLoaderViewController* owner=weakSelf;
        if(!owner||owner->_startEpoch!=epoch)return;
        if(!ready||!owner->_visible){
            BWStopHUD();owner->_hudFlow.fail(message.UTF8String?:"HUD startup failed");owner->_launchPending=NO;[owner setBusy:NO];
            owner->_stageTitle.text=@"HUD не запущен";owner->_stageDetail.text=message;MDSetLabelColor(owner->_stageDetail,0xF2B8B5);owner->_stageIcon.image=[UIImage systemImageNamed:@"exclamationmark.circle"];owner->_stageIcon.tintColor=MDColor(0xF2B8B5);return;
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
                MDSetLabelColor(current->_stageDetail,success?0xCAC4D0:0xF2B8B5);
            });
        }];
    });
}
- (void)openMenu {
    if(!_visible||self.presentedViewController||_launchPending||_exportPending||!_flow.begin())return;
    BWDiagnosticEvent(@"loader.menu",@"Preparing menu resources");
    [self setBusy:YES];_stageTitle.text=@"Проверка ресурсов";_stageDetail.text=@"Подготовка к запуску.";MDSetLabelColor(_stageDetail,0xCAC4D0);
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
                [current presentViewController:menu animated:!MDReduceMotion() completion:nil];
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

