#import "LoaderViewController.h"
#import "Diagnostics.h"
#import "AppearanceStore.hpp"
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
    case 0x211F26:rgb=p.surface;break;
    case 0xEADDFF:rgb=p.elevated;break;
    case 0xD0BCFF:case 0xBFA6F3:rgb=p.accent;break;
    case 0x381E72:case 0x21005D:rgb=p.onAccent;break;
    case 0xE6E0E9:rgb=p.text;break;
    case 0xCAC4D0:case 0x938F99:rgb=p.secondary;break;
    case 0xF2B8B5:rgb=p.error;break;
    }
    return MDRawColor(rgb,alpha);
}
bool MDReduceMotion(){return UIAccessibilityIsReduceMotionEnabled();}
UIFont* MDFont(CGFloat size,UIFontWeight weight){
    UIFont* base=[UIFont systemFontOfSize:size weight:weight];
    if(size>=26){UIFontDescriptor* rounded=[base.fontDescriptor fontDescriptorWithDesign:UIFontDescriptorSystemDesignRounded];if(rounded)base=[UIFont fontWithDescriptor:rounded size:size];}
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
UIView* MDCard(NSArray<UIView*>* views){MDPanel* card=[MDPanel new];card.translatesAutoresizingMaskIntoConstraints=NO;card.layer.cornerRadius=28;card.layer.cornerCurve=kCACornerCurveContinuous;UIStackView* stack=MDColumn(views,14);[card addSubview:stack];[NSLayoutConstraint activateConstraints:@[[stack.leadingAnchor constraintEqualToAnchor:card.leadingAnchor constant:20],[stack.trailingAnchor constraintEqualToAnchor:card.trailingAnchor constant:-20],[stack.topAnchor constraintEqualToAnchor:card.topAnchor constant:22],[stack.bottomAnchor constraintEqualToAnchor:card.bottomAnchor constant:-22]]];return card;}
void MDApplyTheme(UIView* view){
    if([view isKindOfClass:MDThemeLabel.class])((UILabel*)view).textColor=MDColor(((MDThemeLabel*)view).sourceRGB);
    if([view isKindOfClass:MDPanel.class]){view.backgroundColor=MDColor(0x211F26);view.layer.borderWidth=.5;view.layer.borderColor=MDRawColor(bezwrite::appearancePalette(loaderAppearance,loaderSystemLight).border,.6).CGColor;}
    if([view isKindOfClass:UIButton.class]){UIButton* button=(UIButton*)view;button.tintColor=MDColor(0xD0BCFF);if(button.configuration){UIButtonConfiguration* config=[button.configuration copy];config.baseForegroundColor=MDColor(0xD0BCFF);button.configuration=config;}}
    for(UIView* child in view.subviews)MDApplyTheme(child);
    [view setNeedsDisplay];
}
}

@interface MDPillSelector:UIControl
@property(nonatomic)NSInteger selectedSegmentIndex;
- (instancetype)initWithTitles:(NSArray<NSString*>*)titles symbols:(NSArray<NSString*>*)symbols compact:(BOOL)compact;
- (void)refreshTheme;
@end
@implementation MDPillSelector {
    NSArray<NSString*>* _titles;
    NSArray<NSString*>* _symbols;
    NSArray<UIButton*>* _buttons;
    UIStackView* _row;
    BOOL _compact;
}
@synthesize selectedSegmentIndex=_selectedSegmentIndex;
- (instancetype)initWithTitles:(NSArray<NSString*>*)titles symbols:(NSArray<NSString*>*)symbols compact:(BOOL)compact {
    self=[super initWithFrame:CGRectZero];if(!self)return nil;
    _titles=[titles copy];_symbols=[symbols copy];_compact=compact;
    self.translatesAutoresizingMaskIntoConstraints=NO;self.layer.cornerRadius=36;self.layer.cornerCurve=kCACornerCurveContinuous;
    NSMutableArray<UIButton*>* buttons=[NSMutableArray new];
    for(NSUInteger i=0;i<titles.count;++i){
        UIButton* button=[UIButton buttonWithType:UIButtonTypeSystem];button.tag=i;
        button.accessibilityLabel=titles[i];button.accessibilityIdentifier=[NSString stringWithFormat:@"%@.%lu",compact?@"loader.tab":@"loader.mode",(unsigned long)i];
        [button addTarget:self action:@selector(choose:) forControlEvents:UIControlEventTouchUpInside];
        [button.widthAnchor constraintGreaterThanOrEqualToConstant:48].active=YES;
        [button.heightAnchor constraintGreaterThanOrEqualToConstant:48].active=YES;
        [buttons addObject:button];
    }
    _buttons=[buttons copy];_row=[[UIStackView alloc]initWithArrangedSubviews:_buttons];
    _row.translatesAutoresizingMaskIntoConstraints=NO;_row.spacing=4;_row.distribution=compact?UIStackViewDistributionFillProportionally:UIStackViewDistributionFillEqually;
    [self addSubview:_row];CGFloat inset=compact?8:0;
    [NSLayoutConstraint activateConstraints:@[[_row.leadingAnchor constraintEqualToAnchor:self.leadingAnchor constant:inset],[_row.trailingAnchor constraintEqualToAnchor:self.trailingAnchor constant:-inset],[_row.topAnchor constraintEqualToAnchor:self.topAnchor constant:inset],[_row.bottomAnchor constraintEqualToAnchor:self.bottomAnchor constant:-inset]]];
    [self refreshTheme];return self;
}
- (void)setSelectedSegmentIndex:(NSInteger)index {
    if(index<0||index>=NSInteger(_buttons.count))return;
    _selectedSegmentIndex=index;[self refreshTheme];
}
- (void)setEnabled:(BOOL)enabled {
    [super setEnabled:enabled];for(UIButton* button in _buttons)button.enabled=enabled;self.alpha=enabled?1:.5;
}
- (void)choose:(UIButton*)sender {
    if(!self.enabled||sender.tag==_selectedSegmentIndex)return;
    [self layoutIfNeeded];self.selectedSegmentIndex=sender.tag;
    [UIView animateWithDuration:MDReduceMotion()?0:.38 delay:0 usingSpringWithDamping:.78 initialSpringVelocity:.4 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction animations:^{[self layoutIfNeeded];} completion:nil];
    [[[UISelectionFeedbackGenerator alloc]init] selectionChanged];
    [self sendActionsForControlEvents:UIControlEventValueChanged];
}
- (void)refreshTheme {
    const auto palette=bezwrite::appearancePalette(loaderAppearance,false);
    self.backgroundColor=_compact?MDRawColor(palette.elevated):UIColor.clearColor;
    self.layer.borderWidth=_compact?.5:0;self.layer.borderColor=MDRawColor(palette.border).CGColor;
    for(NSUInteger i=0;i<_buttons.count;++i){
        BOOL selected=NSInteger(i)==_selectedSegmentIndex;UIButton* button=_buttons[i];
        UIButtonConfiguration* config=[UIButtonConfiguration plainButtonConfiguration];
        config.title=(!_compact||selected)?_titles[i]:nil;config.image=[UIImage systemImageNamed:_symbols[i]];
        config.preferredSymbolConfigurationForImage=[UIImageSymbolConfiguration configurationWithPointSize:_compact?20:18 weight:UIImageSymbolWeightSemibold];
        config.imagePadding=_compact?8:6;config.cornerStyle=UIButtonConfigurationCornerStyleCapsule;
        CGFloat horizontalInset=_compact?(selected?18:12):10;
        config.contentInsets=NSDirectionalEdgeInsetsMake(10,horizontalInset,10,horizontalInset);
        config.baseForegroundColor=MDRawColor(selected?palette.accent:palette.secondary);
        UIBackgroundConfiguration* background=[UIBackgroundConfiguration clearConfiguration];
        background.backgroundColor=selected?MDRawColor(palette.accent,palette.light?.14:.18):UIColor.clearColor;config.background=background;
        config.titleTextAttributesTransformer=^NSDictionary*(NSDictionary* incoming){NSMutableDictionary* attributes=[incoming mutableCopy];attributes[NSFontAttributeName]=MDFont(14,UIFontWeightSemibold);return attributes;};
        button.configuration=config;button.accessibilityTraits=UIAccessibilityTraitButton|(selected?UIAccessibilityTraitSelected:0);
    }
}
@end

@interface MDAccentPicker:UIControl
@property(nonatomic)NSInteger selectedSegmentIndex;
- (void)refreshTheme;
@end
@implementation MDAccentPicker {
    NSArray<UIButton*>* _buttons;
}
@synthesize selectedSegmentIndex=_selectedSegmentIndex;
- (instancetype)initWithFrame:(CGRect)frame {
    self=[super initWithFrame:frame];if(!self)return nil;
    self.translatesAutoresizingMaskIntoConstraints=NO;
    NSArray* names=@[@"Лёд",@"Лиловый",@"Мята",@"Янтарь",@"Графит"];
    NSMutableArray* buttons=[NSMutableArray new];
    for(NSUInteger i=0;i<names.count;++i){
        UIButton* button=[UIButton buttonWithType:UIButtonTypeSystem];button.tag=i;button.accessibilityLabel=names[i];
        [button addTarget:self action:@selector(choose:) forControlEvents:UIControlEventTouchUpInside];
        [button.widthAnchor constraintEqualToConstant:44].active=YES;[button.heightAnchor constraintEqualToConstant:44].active=YES;
        button.layer.cornerRadius=22;button.layer.cornerCurve=kCACornerCurveContinuous;[buttons addObject:button];
    }
    _buttons=[buttons copy];UIStackView* row=[[UIStackView alloc]initWithArrangedSubviews:_buttons];row.translatesAutoresizingMaskIntoConstraints=NO;row.distribution=UIStackViewDistributionEqualSpacing;[self addSubview:row];
    [NSLayoutConstraint activateConstraints:@[[row.leadingAnchor constraintEqualToAnchor:self.leadingAnchor],[row.trailingAnchor constraintEqualToAnchor:self.trailingAnchor],[row.topAnchor constraintEqualToAnchor:self.topAnchor],[row.bottomAnchor constraintEqualToAnchor:self.bottomAnchor]]];
    [self refreshTheme];return self;
}
- (void)setSelectedSegmentIndex:(NSInteger)index {if(index<0||index>=NSInteger(_buttons.count))return;_selectedSegmentIndex=index;[self refreshTheme];}
- (void)choose:(UIButton*)sender {
    if(!self.enabled||sender.tag==_selectedSegmentIndex)return;
    self.selectedSegmentIndex=sender.tag;[[[UISelectionFeedbackGenerator alloc]init] selectionChanged];[self sendActionsForControlEvents:UIControlEventValueChanged];
}
- (void)refreshTheme {
    for(NSUInteger i=0;i<_buttons.count;++i){
        auto appearance=loaderAppearance;appearance.palette=int(i);const auto palette=bezwrite::appearancePalette(appearance,false);
        UIButton* button=_buttons[i];BOOL selected=NSInteger(i)==_selectedSegmentIndex;
        button.backgroundColor=MDRawColor(palette.accent);button.tintColor=MDRawColor(palette.onAccent);
        button.layer.borderWidth=selected?3:0;button.layer.borderColor=MDRawColor(palette.text).CGColor;
        [button setImage:selected?[UIImage systemImageNamed:@"checkmark" withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:18 weight:UIImageSymbolWeightBold]]:nil forState:UIControlStateNormal];
        button.accessibilityTraits=UIAccessibilityTraitButton|(selected?UIAccessibilityTraitSelected:0);
    }
}
@end

@interface MDLaunchBackdrop:UIView
@end
@implementation MDLaunchBackdrop
- (void)drawRect:(CGRect)rect {
    [MDColor(0x141218) setFill];UIRectFill(self.bounds);
    if(!bezwrite::appearancePalette(loaderAppearance,loaderSystemLight).light)return;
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
    self.translatesAutoresizingMaskIntoConstraints=NO;self.backgroundColor=MDColor(0xD0BCFF);self.layer.cornerRadius=36;self.layer.cornerCurve=kCACornerCurveContinuous;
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
    MDPillSelector* _tabs;
    UIScrollView* _launchScroll;UIScrollView* _themeScroll;
    MDAccentPicker* _themePalette;MDPillSelector* _themeMode;
    UILabel* _appearanceStatus;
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
    UILabel* build=MDText([NSString stringWithFormat:@"%@ (%@)",version,revision],12,UIFontWeightMedium,0x938F99);
    UIStackView* header=[[UIStackView alloc]initWithArrangedSubviews:@[mark,MDColumn(@[brand,build],3)]];header.spacing=14;header.alignment=UIStackViewAlignmentCenter;header.translatesAutoresizingMaskIntoConstraints=NO;[self.view addSubview:header];
    _tabs=[[MDPillSelector alloc]initWithTitles:@[@"Запуск",@"Оформление"] symbols:@[@"play.fill",@"gearshape"] compact:YES];_tabs.accessibilityIdentifier=@"loader.navigation";_tabs.selectedSegmentIndex=0;_tabs.translatesAutoresizingMaskIntoConstraints=NO;[_tabs addTarget:self action:@selector(switchTab) forControlEvents:UIControlEventValueChanged];[self.view addSubview:_tabs];
    _launchScroll=[UIScrollView new];_themeScroll=[UIScrollView new];
    for(UIScrollView* scroll in @[_launchScroll,_themeScroll]){scroll.translatesAutoresizingMaskIntoConstraints=NO;scroll.showsVerticalScrollIndicator=NO;scroll.alwaysBounceVertical=YES;[self.view addSubview:scroll];}
    _themeScroll.hidden=YES;
    _telegram=[UIButton buttonWithType:UIButtonTypeSystem];_telegram.translatesAutoresizingMaskIntoConstraints=NO;
    UIButtonConfiguration* support=[UIButtonConfiguration plainButtonConfiguration];support.title=@"@BezWrite";support.image=[UIImage systemImageNamed:@"paperplane"];
    support.imagePadding=7;support.contentInsets=NSDirectionalEdgeInsetsMake(8,16,8,16);_telegram.configuration=support;[_telegram addTarget:self action:@selector(openTelegram) forControlEvents:UIControlEventTouchUpInside];[self.view addSubview:_telegram];
    NSLayoutConstraint* navigationWidth=[_tabs.widthAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.widthAnchor multiplier:.78];navigationWidth.priority=UILayoutPriorityDefaultHigh;
    [NSLayoutConstraint activateConstraints:@[[header.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor constant:22],[header.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-22],[header.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor constant:16],[header.heightAnchor constraintGreaterThanOrEqualToConstant:56],[_tabs.centerXAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.centerXAnchor],navigationWidth,[_tabs.widthAnchor constraintLessThanOrEqualToConstant:360],[_tabs.leadingAnchor constraintGreaterThanOrEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor constant:22],[_tabs.trailingAnchor constraintLessThanOrEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-22],[_tabs.bottomAnchor constraintEqualToAnchor:_telegram.topAnchor constant:-12],[_tabs.heightAnchor constraintEqualToConstant:72],[_telegram.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],[_telegram.bottomAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.bottomAnchor constant:-6]]];
    for(UIScrollView* scroll in @[_launchScroll,_themeScroll])[NSLayoutConstraint activateConstraints:@[[scroll.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor],[scroll.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor],[scroll.topAnchor constraintEqualToAnchor:header.bottomAnchor constant:16],[scroll.bottomAnchor constraintEqualToAnchor:_tabs.topAnchor constant:-12]]];

    UIView* hero=MDCard(@[MDText(@"ПАНЕЛЬ УПРАВЛЕНИЯ",10,UIFontWeightSemibold,0xD0BCFF),MDText(@"Запуск",32,UIFontWeightBold,0xE6E0E9),MDText(@"Standoff 2 · HUD и меню в одном месте",14,UIFontWeightRegular,0xCAC4D0)]);
    _stageTitle=MDText(@"Запустить игру",17,UIFontWeightSemibold,0xE6E0E9);
    _stageDetail=MDText(@"Start подготовит HUD и затем откроет Standoff 2.",13,UIFontWeightRegular,0xCAC4D0);_stageDetail.numberOfLines=5;
    _stageIcon=[[UIImageView alloc]initWithImage:[UIImage systemImageNamed:@"arrow.up.right.circle"]];_stageIcon.translatesAutoresizingMaskIntoConstraints=NO;_stageIcon.contentMode=UIViewContentModeScaleAspectFit;[_stageIcon.widthAnchor constraintEqualToConstant:25].active=YES;[_stageIcon.heightAnchor constraintEqualToConstant:25].active=YES;
    UIStackView* status=[[UIStackView alloc]initWithArrangedSubviews:@[MDColumn(@[_stageTitle,_stageDetail],7),_stageIcon]];status.spacing=16;status.alignment=UIStackViewAlignmentCenter;
    UIView* statusCard=MDCard(@[status]);
    _start=[MDStartControl new];[_start.heightAnchor constraintEqualToConstant:72].active=YES;[_start addTarget:self action:@selector(start) forControlEvents:UIControlEventTouchUpInside];
    _menuButton=[self actionButton:@"Меню BezWrite" symbol:@"slider.horizontal.3" action:@selector(openMenu)];
    _stopButton=[self actionButton:@"Остановить HUD" symbol:@"stop.circle" action:@selector(stopHUD)];
    _logsButton=[self actionButton:@"Поделиться логом" symbol:@"doc.text.magnifyingglass" action:@selector(shareDiagnosticLog)];
    UIStackView* actions=MDColumn(@[_menuButton,_stopButton,_logsButton],5);
    [self mountStack:MDColumn(@[hero,statusCard,_start,MDCard(@[actions])],16) inScroll:_launchScroll];

    _themePalette=[MDAccentPicker new];_themePalette.selectedSegmentIndex=_appearance.palette;_themePalette.accessibilityIdentifier=@"loader.accent";
    _themeMode=[[MDPillSelector alloc]initWithTitles:@[@"AMOLED",@"Светлая"] symbols:@[@"moon.stars",@"sun.max"] compact:NO];_themeMode.selectedSegmentIndex=_appearance.mode;_themeMode.accessibilityIdentifier=@"loader.mode";
    for(UIControl* control in @[_themePalette,_themeMode]){[control.heightAnchor constraintGreaterThanOrEqualToConstant:44].active=YES;[control addTarget:self action:@selector(themeChanged) forControlEvents:UIControlEventValueChanged];}
    _appearanceStatus=MDText(@"",12,UIFontWeightRegular,0xF2B8B5);_appearanceStatus.hidden=YES;
    UIView* options=MDCard(@[MDText(@"Акцент",16,UIFontWeightSemibold,0xE6E0E9),_themePalette,MDText(@"Режим",16,UIFontWeightSemibold,0xE6E0E9),_themeMode,_appearanceStatus]);
    [self mountStack:MDColumn(@[options],16) inScroll:_themeScroll];
    [self applyAppearance];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(resignActive) name:UIApplicationWillResignActiveNotification object:nil];
}
- (UIButton*)actionButton:(NSString*)title symbol:(NSString*)symbol action:(SEL)action {
    UIButton* button=[UIButton buttonWithType:UIButtonTypeSystem];
    UIButtonConfiguration* config=[UIButtonConfiguration plainButtonConfiguration];config.title=title;config.image=[UIImage systemImageNamed:symbol];config.imagePadding=10;config.contentInsets=NSDirectionalEdgeInsetsMake(12,10,12,10);button.configuration=config;
    button.contentHorizontalAlignment=UIControlContentHorizontalAlignmentLeading;[button.heightAnchor constraintGreaterThanOrEqualToConstant:48].active=YES;[button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];return button;
}
- (void)switchTab {_launchScroll.hidden=_tabs.selectedSegmentIndex!=0;_themeScroll.hidden=_tabs.selectedSegmentIndex!=1;UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification,_tabs.selectedSegmentIndex==0?_launchScroll:_themeScroll);}
- (void)applyAppearance {
    loaderAppearance=_appearance;
    UIUserInterfaceStyle style=_appearance.mode==1?UIUserInterfaceStyleLight:UIUserInterfaceStyleDark;
    if(self.overrideUserInterfaceStyle!=style)self.overrideUserInterfaceStyle=style;
    loaderSystemLight=self.traitCollection.userInterfaceStyle==UIUserInterfaceStyleLight;
    MDApplyTheme(self.view);[_start refreshTheme];[_tabs refreshTheme];[_themePalette refreshTheme];[_themeMode refreshTheme];
    _stageIcon.tintColor=MDColor(((MDThemeLabel*)_stageDetail).sourceRGB==0xF2B8B5?0xF2B8B5:0xD0BCFF);
    [self setNeedsStatusBarAppearanceUpdate];
}
- (void)themeChanged {
    _appearance.palette=int(_themePalette.selectedSegmentIndex);_appearance.mode=int(_themeMode.selectedSegmentIndex);
    NSError* error=nil;BOOL saved=bezwrite::saveAppearance(_appearance,nil,&error);
    _appearanceStatus.hidden=saved;
    _appearanceStatus.text=saved?@"":@"Не удалось сохранить. Тема действует до закрытия приложения; диагностика доступна через «Поделиться логом».";
    [self applyAppearance];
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
        NSString* fallback=nil;
        if(!url){BWDiagnosticEvent(@"export.text-fallback",error.description);fallback=BWDiagnosticsText();}
        dispatch_async(dispatch_get_main_queue(),^{
            BWLoaderViewController* owner=weakSelf;if(!owner)return;owner->_exportPending=NO;owner->_tabs.enabled=YES;owner->_logsButton.enabled=YES;
            MDSetButtonTitle(owner->_logsButton,@"Поделиться логом");
            if(!owner->_visible||owner.presentedViewController||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
            id item=url?:fallback?:@"BezWrite: diagnostic report unavailable";
            UIActivityViewController* share=[[UIActivityViewController alloc]initWithActivityItems:@[item] applicationActivities:nil];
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
            BOOL denied=[message containsString:@"Operation not permitted"];
            owner->_stageTitle.text=denied?@"Запуск HUD запрещён":@"HUD не запущен";
            owner->_stageDetail.text=denied?@"Система отклонила подготовку процесса (EPERM). Подробности доступны через «Поделиться логом».":message;
            MDSetLabelColor(owner->_stageDetail,0xF2B8B5);owner->_stageIcon.image=[UIImage systemImageNamed:@"exclamationmark.circle"];owner->_stageIcon.tintColor=MDColor(0xF2B8B5);return;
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

