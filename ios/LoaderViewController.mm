#import "LoaderViewController.h"
#import "LauncherPreferences.h"
#import "BezWriteViewController.h"
#import "ProfileLoader.hpp"
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "StartupFlow.hpp"
#include <array>
#include <cstdint>
#include <cmath>

namespace {
UIColor* BWColor(CGFloat r,CGFloat g,CGFloat b,CGFloat a=1){return [UIColor colorWithRed:r green:g blue:b alpha:a];}
UILabel* BWText(NSString* text,CGFloat size,UIFontWeight weight,UIColor* color){
    UILabel* label=[UILabel new];label.translatesAutoresizingMaskIntoConstraints=NO;label.text=text;
    label.font=[UIFont systemFontOfSize:size weight:weight];label.textColor=color;label.numberOfLines=0;return label;
}
CGFloat BWRandom(std::uint32_t& seed){seed=seed*1664525u+1013904223u;return CGFloat(seed&0xffffff)/CGFloat(0x1000000);}
void BWFern(CGContextRef context,CGPoint origin,CGFloat angle,CGFloat length,int depth){
    if(depth<0||length<3)return;
    const CGPoint tip={origin.x+std::cos(angle)*length,origin.y+std::sin(angle)*length};
    CGContextSetStrokeColorWithColor(context,BWColor(.76,.87,.96,.10+depth*.055).CGColor);
    CGContextSetLineWidth(context,depth>1?.9:.45);
    CGContextMoveToPoint(context,origin.x,origin.y);CGContextAddLineToPoint(context,tip.x,tip.y);CGContextStrokePath(context);
    if(depth==0)return;
    for(int i=1;i<=6;++i){const CGFloat t=i/7.0;CGPoint p={origin.x+(tip.x-origin.x)*t,origin.y+(tip.y-origin.y)*t};
        const CGFloat branch=length*(1-t)*.43;
        BWFern(context,p,angle-.60,branch,depth-1);BWFern(context,p,angle+.60,branch,depth-1);
    }
}
void BWFrost(CGContextRef context,CGRect rect){
    std::uint32_t seed=0x5be2a49a;
    std::array<CGPoint,44> points{};
    for(auto& p:points)p={rect.origin.x+BWRandom(seed)*rect.size.width,rect.origin.y+BWRandom(seed)*rect.size.height};
    CGContextSetLineWidth(context,.65);
    for(std::size_t i=0;i<points.size();++i)for(std::size_t j=i+1;j<points.size();++j){
        const CGFloat d=std::hypot(points[i].x-points[j].x,points[i].y-points[j].y);
        if(d>rect.size.width*.25)continue;
        CGContextSetStrokeColorWithColor(context,[UIColor colorWithWhite:1 alpha:.12+BWRandom(seed)*.23].CGColor);
        CGContextMoveToPoint(context,points[i].x,points[i].y);CGContextAddLineToPoint(context,points[j].x,points[j].y);CGContextStrokePath(context);
    }
}
}

@interface BWBackdrop:UIView
@property(nonatomic)BOOL midnight;
@end
@implementation BWBackdrop
- (void)setMidnight:(BOOL)value{_midnight=value;[self setNeedsDisplay];}
- (void)drawRect:(CGRect)rect {
    CGContextRef context=UIGraphicsGetCurrentContext();
    NSArray* colors=self.midnight?@[(__bridge id)BWColor(.025,.035,.065).CGColor,(__bridge id)BWColor(.012,.018,.035).CGColor]:
        @[(__bridge id)BWColor(.045,.065,.09).CGColor,(__bridge id)BWColor(.018,.023,.032).CGColor];
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();CGGradientRef gradient=CGGradientCreateWithColors(space,(__bridge CFArrayRef)colors,nullptr);
    CGContextDrawLinearGradient(context,gradient,CGPointZero,CGPointMake(CGRectGetWidth(self.bounds),CGRectGetHeight(self.bounds)),0);
    CGGradientRelease(gradient);CGColorSpaceRelease(space);
    if(!self.midnight){const CGFloat w=CGRectGetWidth(self.bounds),h=CGRectGetHeight(self.bounds),size=MIN(w*.48,190);
        BWFern(context,{0,h-4},-1.42,size,3);BWFern(context,{0,h-8},-.62,size*.94,3);
        BWFern(context,{w,h-4},-1.72,size,3);BWFern(context,{w,h-8},-2.52,size*.94,3);
    }
}
@end

@interface BWIceSurface:UIView
@property(nonatomic)BOOL midnight;
@property(nonatomic)BOOL pill;
@end
@implementation BWIceSurface
- (void)setMidnight:(BOOL)value{_midnight=value;[self setNeedsDisplay];}
- (void)layoutSubviews{[super layoutSubviews];self.layer.cornerRadius=self.pill?self.bounds.size.height*.5:0;self.clipsToBounds=YES;}
- (void)drawRect:(CGRect)rect {
    CGContextRef context=UIGraphicsGetCurrentContext();
    NSArray* colors=self.midnight?@[(__bridge id)BWColor(.24,.45,.75).CGColor,(__bridge id)BWColor(.11,.23,.47).CGColor]:
        @[(__bridge id)BWColor(.91,.97,1).CGColor,(__bridge id)BWColor(.56,.69,.79).CGColor,(__bridge id)BWColor(.85,.94,1).CGColor];
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();CGGradientRef gradient=CGGradientCreateWithColors(space,(__bridge CFArrayRef)colors,nullptr);
    CGContextDrawLinearGradient(context,gradient,CGPointZero,CGPointMake(rect.size.width*.2,rect.size.height),0);
    CGGradientRelease(gradient);CGColorSpaceRelease(space);
    if(!self.midnight)BWFrost(context,self.bounds);
    if(self.pill){UIBezierPath* rim=[UIBezierPath bezierPathWithRoundedRect:CGRectInset(self.bounds,1,1) cornerRadius:self.bounds.size.height*.5];
        [[UIColor colorWithWhite:1 alpha:.65] setStroke];rim.lineWidth=1.4;[rim stroke];}
}
@end

@interface BWStartButton:UIControl
@property(nonatomic,strong)BWIceSurface* surface;
@property(nonatomic,strong)UILabel* caption;
@property(nonatomic,strong)UIImageView* play;
@property(nonatomic,strong)UIActivityIndicatorView* spinner;
- (void)setBusy:(BOOL)busy;
@end
@implementation BWStartButton
- (instancetype)initWithFrame:(CGRect)frame {
    self=[super initWithFrame:frame];if(!self)return nil;
    self.translatesAutoresizingMaskIntoConstraints=NO;self.isAccessibilityElement=YES;self.accessibilityTraits=UIAccessibilityTraitButton;
    _surface=[BWIceSurface new];_surface.pill=YES;_surface.userInteractionEnabled=NO;_surface.translatesAutoresizingMaskIntoConstraints=NO;[self addSubview:_surface];
    _caption=BWText(@"Start",23,UIFontWeightSemibold,BWColor(.02,.04,.06));
    _play=[[UIImageView alloc]initWithImage:[UIImage systemImageNamed:@"play.fill"]];_play.tintColor=BWColor(.02,.04,.06);_play.translatesAutoresizingMaskIntoConstraints=NO;
    [_play.widthAnchor constraintEqualToConstant:18].active=YES;[_play.heightAnchor constraintEqualToConstant:20].active=YES;
    _spinner=[[UIActivityIndicatorView alloc]initWithActivityIndicatorStyle:UIActivityIndicatorViewStyleMedium];_spinner.color=BWColor(.02,.04,.06);_spinner.hidden=YES;
    UIStackView* content=[[UIStackView alloc]initWithArrangedSubviews:@[_spinner,_play,_caption]];content.spacing=10;content.alignment=UIStackViewAlignmentCenter;
    content.userInteractionEnabled=NO;content.translatesAutoresizingMaskIntoConstraints=NO;[self addSubview:content];
    [NSLayoutConstraint activateConstraints:@[[_surface.leadingAnchor constraintEqualToAnchor:self.leadingAnchor],[_surface.trailingAnchor constraintEqualToAnchor:self.trailingAnchor],
        [_surface.topAnchor constraintEqualToAnchor:self.topAnchor],[_surface.bottomAnchor constraintEqualToAnchor:self.bottomAnchor],
        [content.centerXAnchor constraintEqualToAnchor:self.centerXAnchor],[content.centerYAnchor constraintEqualToAnchor:self.centerYAnchor]]];
    self.accessibilityLabel=@"Start. Открыть меню BezWrite";return self;
}
- (void)setHighlighted:(BOOL)highlighted{[super setHighlighted:highlighted];[UIView animateWithDuration:.12 animations:^{self.transform=highlighted?CGAffineTransformMakeScale(.98,.98):CGAffineTransformIdentity;}];}
- (BOOL)beginTracking:(UITouch*)touch withEvent:(UIEvent*)event{self.highlighted=YES;return self.enabled;}
- (BOOL)continueTracking:(UITouch*)touch withEvent:(UIEvent*)event{self.highlighted=CGRectContainsPoint(self.bounds,[touch locationInView:self]);return YES;}
- (void)endTracking:(UITouch*)touch withEvent:(UIEvent*)event{self.highlighted=NO;}
- (void)cancelTrackingWithEvent:(UIEvent*)event{self.highlighted=NO;}
- (BOOL)accessibilityActivate{if(!self.enabled)return NO;[self sendActionsForControlEvents:UIControlEventTouchUpInside];return YES;}
- (void)setBusy:(BOOL)busy{self.enabled=!busy;self.play.hidden=busy;self.spinner.hidden=!busy;self.caption.text=busy?@"Подготовка":@"Start";
    if(busy)[self.spinner startAnimating];else [self.spinner stopAnimating];self.alpha=busy?.8:1;}
@end

@interface BWLoaderViewController()<UITableViewDataSource,UITableViewDelegate,UIDocumentPickerDelegate>
@end
@implementation BWLoaderViewController {
    BWBackdrop* _backdrop;
    UIView* _homePanel;UIView* _filesPanel;UIScrollView* _settingsPanel;
    UIStackView* _hero;BWIceSurface* _logo;UILabel* _logoMask;
    UILabel* _title;UILabel* _status;UIButton* _gear;UIButton* _back;UIButton* _home;UIButton* _files;UIButton* _telegram;
    BWStartButton* _start;UITableView* _table;NSArray<NSURL*>* _profileFiles;
    UISwitch* _autoSwitch;UISwitch* _greetingSwitch;UISwitch* _snowSwitch;UIButton* _themeValue;UIButton* _linkValue;
    CAEmitterLayer* _snow;
    bezwrite::StartupFlow _flow;
    NSUInteger _startEpoch;
    NSInteger _page,_previousPage;
    BOOL _visible,_greeted;
}
- (BOOL)prefersStatusBarHidden{return NO;}
- (UIStatusBarStyle)preferredStatusBarStyle{return UIStatusBarStyleLightContent;}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations{return UIInterfaceOrientationMaskPortrait;}
- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation{return UIInterfaceOrientationPortrait;}
- (void)viewDidLoad {
    [super viewDidLoad];self.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    [NSUserDefaults.standardUserDefaults registerDefaults:@{BWThemeKey:@"Frost",BWSnowKey:@NO,BWGreetingKey:@YES,BWOpenGameKey:@NO}];
    _backdrop=[BWBackdrop new];_backdrop.frame=self.view.bounds;_backdrop.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;[self.view addSubview:_backdrop];
    _gear=[self icon:@"gearshape" action:@selector(showSettings)];_back=[self icon:@"chevron.left" action:@selector(goBack)];
    _back.accessibilityLabel=@"Назад";_gear.accessibilityLabel=@"Настройки лоадера";
    _title=BWText(@"",20,UIFontWeightSemibold,UIColor.whiteColor);_title.textAlignment=NSTextAlignmentCenter;[self.view addSubview:_title];
    UIView* footer=[UIView new];footer.translatesAutoresizingMaskIntoConstraints=NO;[self.view addSubview:footer];
    _telegram=[UIButton buttonWithType:UIButtonTypeSystem];_telegram.translatesAutoresizingMaskIntoConstraints=NO;
    UIButtonConfiguration* telegram=[UIButtonConfiguration plainButtonConfiguration];telegram.title=@"Telegram";telegram.image=[UIImage systemImageNamed:@"paperplane"];
    telegram.imagePadding=10;telegram.baseForegroundColor=BWColor(.78,.82,.9);_telegram.configuration=telegram;
    [_telegram addTarget:self action:@selector(openTelegram) forControlEvents:UIControlEventTouchUpInside];[footer addSubview:_telegram];
    _home=[self icon:@"house.fill" action:@selector(showHome)];_files=[self icon:@"folder" action:@selector(showFiles)];
    [_home removeFromSuperview];[_files removeFromSuperview];[footer addSubview:_home];[footer addSubview:_files];
    _home.accessibilityLabel=@"Главная";_files.accessibilityLabel=@"Профили чтения";
    [NSLayoutConstraint activateConstraints:@[
        [_gear.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor constant:8],[_gear.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-18],
        [_gear.widthAnchor constraintEqualToConstant:44],[_gear.heightAnchor constraintEqualToConstant:44],
        [_back.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor constant:16],[_back.centerYAnchor constraintEqualToAnchor:_gear.centerYAnchor],[_back.widthAnchor constraintEqualToConstant:44],[_back.heightAnchor constraintEqualToConstant:44],
        [_title.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],[_title.centerYAnchor constraintEqualToAnchor:_gear.centerYAnchor],
        [footer.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor],[footer.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor],
        [footer.bottomAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.bottomAnchor constant:-8],[footer.heightAnchor constraintEqualToConstant:126],
        [_telegram.topAnchor constraintEqualToAnchor:footer.topAnchor],[_telegram.centerXAnchor constraintEqualToAnchor:footer.centerXAnchor],[_telegram.heightAnchor constraintEqualToConstant:44],
        [_home.topAnchor constraintEqualToAnchor:_telegram.bottomAnchor constant:16],[_home.trailingAnchor constraintEqualToAnchor:footer.centerXAnchor constant:-14],[_home.widthAnchor constraintEqualToConstant:52],[_home.heightAnchor constraintEqualToConstant:52],
        [_files.topAnchor constraintEqualToAnchor:_home.topAnchor],[_files.leadingAnchor constraintEqualToAnchor:footer.centerXAnchor constant:14],[_files.widthAnchor constraintEqualToConstant:52],[_files.heightAnchor constraintEqualToConstant:52]]];
    _homePanel=[UIView new];_filesPanel=[UIView new];_settingsPanel=[UIScrollView new];
    for(UIView* panel in @[_homePanel,_filesPanel,_settingsPanel]){panel.translatesAutoresizingMaskIntoConstraints=NO;[self.view addSubview:panel];
        [NSLayoutConstraint activateConstraints:@[[panel.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor],
            [panel.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor],
            [panel.topAnchor constraintEqualToAnchor:_gear.bottomAnchor constant:8],[panel.bottomAnchor constraintEqualToAnchor:footer.topAnchor constant:-10]]];}
    [self buildHome];[self buildSettings];[self buildFiles];[self applyTheme];[self selectPage:0];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(resignActive) name:UIApplicationWillResignActiveNotification object:nil];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(becomeActive) name:UIApplicationDidBecomeActiveNotification object:nil];
}
- (UIButton*)icon:(NSString*)name action:(SEL)action {
    UIButton* button=[UIButton buttonWithType:UIButtonTypeSystem];button.translatesAutoresizingMaskIntoConstraints=NO;
    UIImageSymbolConfiguration* config=[UIImageSymbolConfiguration configurationWithPointSize:27 weight:UIImageSymbolWeightRegular];
    [button setImage:[UIImage systemImageNamed:name withConfiguration:config] forState:UIControlStateNormal];button.tintColor=UIColor.whiteColor;
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];[self.view addSubview:button];return button;
}
- (void)buildHome {
    UIScrollView* scroll=[UIScrollView new];scroll.translatesAutoresizingMaskIntoConstraints=NO;scroll.showsVerticalScrollIndicator=NO;[_homePanel addSubview:scroll];
    UIView* content=[UIView new];content.translatesAutoresizingMaskIntoConstraints=NO;[scroll addSubview:content];
    UIView* logoBox=[UIView new];[logoBox.heightAnchor constraintEqualToConstant:166].active=YES;
    _logo=[BWIceSurface new];_logo.translatesAutoresizingMaskIntoConstraints=NO;[logoBox addSubview:_logo];
    _logoMask=BWText(@"BW",126,UIFontWeightHeavy,UIColor.whiteColor);_logoMask.textAlignment=NSTextAlignmentCenter;_logoMask.adjustsFontSizeToFitWidth=YES;_logoMask.minimumScaleFactor=.6;_logo.maskView=_logoMask;
    [NSLayoutConstraint activateConstraints:@[[_logo.centerXAnchor constraintEqualToAnchor:logoBox.centerXAnchor],[_logo.centerYAnchor constraintEqualToAnchor:logoBox.centerYAnchor],[_logo.widthAnchor constraintEqualToConstant:214],[_logo.heightAnchor constraintEqualToConstant:166]]];
    UILabel* name=BWText(@"BezWrite",40,UIFontWeightBold,UIColor.whiteColor);name.textAlignment=NSTextAlignmentCenter;
    NSString* version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"]?:@"";
    UILabel* subtitle=BWText([@"Read-only · " stringByAppendingString:version],18,UIFontWeightRegular,BWColor(.69,.73,.81));subtitle.textAlignment=NSTextAlignmentCenter;
    _start=[BWStartButton new];[_start.heightAnchor constraintEqualToConstant:62].active=YES;[_start addTarget:self action:@selector(start) forControlEvents:UIControlEventTouchUpInside];
    _status=BWText(@"",13,UIFontWeightRegular,BWColor(.67,.75,.84));_status.textAlignment=NSTextAlignmentCenter;[_status.heightAnchor constraintGreaterThanOrEqualToConstant:18].active=YES;
    _hero=[[UIStackView alloc]initWithArrangedSubviews:@[logoBox,name,subtitle,_start,_status]];_hero.axis=UILayoutConstraintAxisVertical;_hero.spacing=10;_hero.translatesAutoresizingMaskIntoConstraints=NO;
    [_hero setCustomSpacing:25 afterView:subtitle];[content addSubview:_hero];
    NSLayoutConstraint* contentHeight=[content.heightAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.heightAnchor];contentHeight.priority=UILayoutPriorityDefaultLow;contentHeight.active=YES;
    [NSLayoutConstraint activateConstraints:@[
        [scroll.leadingAnchor constraintEqualToAnchor:_homePanel.leadingAnchor],[scroll.trailingAnchor constraintEqualToAnchor:_homePanel.trailingAnchor],
        [scroll.topAnchor constraintEqualToAnchor:_homePanel.topAnchor],[scroll.bottomAnchor constraintEqualToAnchor:_homePanel.bottomAnchor],
        [content.leadingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.leadingAnchor],[content.trailingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.trailingAnchor],
        [content.topAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.topAnchor],[content.bottomAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.bottomAnchor],
        [content.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor],[content.heightAnchor constraintGreaterThanOrEqualToAnchor:scroll.frameLayoutGuide.heightAnchor],
        [content.heightAnchor constraintGreaterThanOrEqualToConstant:470],[_hero.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:30],[_hero.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-30],
        [_hero.centerYAnchor constraintEqualToAnchor:content.centerYAnchor constant:18],[_hero.topAnchor constraintGreaterThanOrEqualToAnchor:content.topAnchor constant:20],[_hero.bottomAnchor constraintLessThanOrEqualToAnchor:content.bottomAnchor constant:-12]]];
}
- (UIView*)row:(NSString*)title accessory:(UIView*)accessory {
    UIView* row=[UIView new];row.backgroundColor=BWColor(.035,.05,.068,.88);row.translatesAutoresizingMaskIntoConstraints=NO;[row.heightAnchor constraintGreaterThanOrEqualToConstant:56].active=YES;
    UILabel* label=BWText(title,16,UIFontWeightRegular,BWColor(.93,.95,.98));[row addSubview:label];accessory.translatesAutoresizingMaskIntoConstraints=NO;[row addSubview:accessory];
    [NSLayoutConstraint activateConstraints:@[[label.leadingAnchor constraintEqualToAnchor:row.leadingAnchor constant:16],[label.centerYAnchor constraintEqualToAnchor:row.centerYAnchor],
        [label.topAnchor constraintGreaterThanOrEqualToAnchor:row.topAnchor constant:10],[label.bottomAnchor constraintLessThanOrEqualToAnchor:row.bottomAnchor constant:-10],
        [label.trailingAnchor constraintLessThanOrEqualToAnchor:accessory.leadingAnchor constant:-14],[accessory.trailingAnchor constraintEqualToAnchor:row.trailingAnchor constant:-16],
        [accessory.centerYAnchor constraintEqualToAnchor:row.centerYAnchor]]];return row;
}
- (UIView*)group:(NSArray<UIView*>*)rows {
    UIStackView* stack=[UIStackView new];stack.axis=UILayoutConstraintAxisVertical;stack.layer.cornerRadius=16;stack.clipsToBounds=YES;
    for(NSUInteger i=0;i<rows.count;++i){[stack addArrangedSubview:rows[i]];if(i+1<rows.count){UIView* line=[UIView new];line.backgroundColor=BWColor(.26,.31,.36,.35);[line.heightAnchor constraintEqualToConstant:.5].active=YES;[stack addArrangedSubview:line];}}
    return stack;
}
- (UIButton*)valueButton:(NSString*)title action:(SEL)action {
    UIButton* button=[UIButton buttonWithType:UIButtonTypeSystem];[button setTitle:title forState:UIControlStateNormal];button.titleLabel.font=[UIFont systemFontOfSize:15];button.tintColor=BWColor(.72,.79,.9);
    [button.widthAnchor constraintEqualToConstant:94].active=YES;[button.heightAnchor constraintEqualToConstant:44].active=YES;
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];return button;
}
- (void)buildSettings {
    auto* defaults=NSUserDefaults.standardUserDefaults;
    _autoSwitch=[UISwitch new];_autoSwitch.on=[defaults boolForKey:BWOpenGameKey];[_autoSwitch addTarget:self action:@selector(autoChanged) forControlEvents:UIControlEventValueChanged];
    _greetingSwitch=[UISwitch new];_greetingSwitch.on=[defaults boolForKey:BWGreetingKey];[_greetingSwitch addTarget:self action:@selector(greetingChanged) forControlEvents:UIControlEventValueChanged];
    _snowSwitch=[UISwitch new];_snowSwitch.on=[defaults boolForKey:BWSnowKey];[_snowSwitch addTarget:self action:@selector(snowChanged) forControlEvents:UIControlEventValueChanged];
    for(UISwitch* toggle in @[_autoSwitch,_greetingSwitch,_snowSwitch])toggle.onTintColor=BWColor(.46,.65,.49);
    _themeValue=[self valueButton:[defaults stringForKey:BWThemeKey] action:@selector(chooseTheme)];
    _linkValue=[self valueButton:[defaults stringForKey:BWGameURLKey].length?@"Изменить":@"Указать" action:@selector(editGameLink)];
    UILabel* launch=BWText(@"ЗАПУСК",12,UIFontWeightSemibold,BWColor(.67,.72,.81));
    UILabel* appearance=BWText(@"ОФОРМЛЕНИЕ",12,UIFontWeightSemibold,BWColor(.67,.72,.81));
    UILabel* launchNote=BWText(@"Start подготавливает приложение и открывает меню. Для открытия игры укажите поддерживаемую ею ссылку. При уходе BezWrite в фон чтение останавливается.",13,UIFontWeightRegular,BWColor(.65,.70,.79));
    UILabel* snowNote=BWText(@"Снег останавливается, когда лоадер скрыт или приложение неактивно.",13,UIFontWeightRegular,BWColor(.65,.70,.79));
    UIStackView* stack=[[UIStackView alloc]initWithArrangedSubviews:@[launch,[self group:@[[self row:@"Открывать игру после Start" accessory:_autoSwitch],
        [self row:@"Ссылка запуска игры" accessory:_linkValue],[self row:@"Приветствие" accessory:_greetingSwitch]]],launchNote,
        appearance,[self group:@[[self row:@"Тема" accessory:_themeValue],[self row:@"Снег" accessory:_snowSwitch]]],snowNote]];
    stack.axis=UILayoutConstraintAxisVertical;stack.spacing=16;stack.translatesAutoresizingMaskIntoConstraints=NO;[_settingsPanel addSubview:stack];
    [NSLayoutConstraint activateConstraints:@[[stack.leadingAnchor constraintEqualToAnchor:_settingsPanel.contentLayoutGuide.leadingAnchor constant:22],
        [stack.trailingAnchor constraintEqualToAnchor:_settingsPanel.contentLayoutGuide.trailingAnchor constant:-22],[stack.topAnchor constraintEqualToAnchor:_settingsPanel.contentLayoutGuide.topAnchor constant:26],
        [stack.bottomAnchor constraintEqualToAnchor:_settingsPanel.contentLayoutGuide.bottomAnchor constant:-22],[stack.widthAnchor constraintEqualToAnchor:_settingsPanel.frameLayoutGuide.widthAnchor constant:-44]]];
}
- (void)buildFiles {
    UIButton* importButton=[UIButton buttonWithType:UIButtonTypeSystem];importButton.translatesAutoresizingMaskIntoConstraints=NO;[importButton setTitle:@"＋ Импортировать JSON-профиль" forState:UIControlStateNormal];
    importButton.titleLabel.font=[UIFont systemFontOfSize:16 weight:UIFontWeightMedium];importButton.tintColor=BWColor(.66,.83,1);[importButton addTarget:self action:@selector(importProfile) forControlEvents:UIControlEventTouchUpInside];[_filesPanel addSubview:importButton];
    _table=[[UITableView alloc]initWithFrame:CGRectZero style:UITableViewStylePlain];_table.translatesAutoresizingMaskIntoConstraints=NO;_table.backgroundColor=UIColor.clearColor;
    _table.dataSource=self;_table.delegate=self;_table.rowHeight=66;_table.separatorColor=BWColor(.24,.29,.35,.4);_table.tableFooterView=[UIView new];_table.tintColor=BWColor(.7,.86,1);[_filesPanel addSubview:_table];
    [NSLayoutConstraint activateConstraints:@[[importButton.topAnchor constraintEqualToAnchor:_filesPanel.topAnchor constant:8],[importButton.leadingAnchor constraintEqualToAnchor:_filesPanel.leadingAnchor constant:16],
        [importButton.trailingAnchor constraintEqualToAnchor:_filesPanel.trailingAnchor constant:-16],[importButton.heightAnchor constraintEqualToConstant:48],
        [_table.topAnchor constraintEqualToAnchor:importButton.bottomAnchor constant:12],[_table.leadingAnchor constraintEqualToAnchor:_filesPanel.leadingAnchor constant:16],
        [_table.trailingAnchor constraintEqualToAnchor:_filesPanel.trailingAnchor constant:-16],[_table.bottomAnchor constraintEqualToAnchor:_filesPanel.bottomAnchor]]];
    [self reloadProfiles];
}
- (void)selectPage:(NSInteger)page {
    _page=page;_homePanel.hidden=page!=0;_filesPanel.hidden=page!=1;_settingsPanel.hidden=page!=2;
    _gear.hidden=page==2;_back.hidden=page!=2;_title.text=page==2?@"Настройки":page==1?@"Профили":@"";
    _home.tintColor=page==0?UIColor.whiteColor:BWColor(.5,.57,.67);_files.tintColor=page==1?UIColor.whiteColor:BWColor(.5,.57,.67);
    if(page==1)[self reloadProfiles];
}
- (void)showHome{[self selectPage:0];}
- (void)showFiles{[self selectPage:1];}
- (void)showSettings{_previousPage=_page;[self selectPage:2];}
- (void)goBack{[self selectPage:_previousPage];}
- (void)applyTheme {
    const BOOL midnight=[[NSUserDefaults.standardUserDefaults stringForKey:BWThemeKey] isEqualToString:@"Midnight"];
    _backdrop.midnight=midnight;_logo.midnight=midnight;_start.surface.midnight=midnight;
    _start.caption.textColor=midnight?UIColor.whiteColor:BWColor(.02,.04,.06);_start.play.tintColor=_start.caption.textColor;_start.spinner.color=_start.caption.textColor;
    [_themeValue setTitle:midnight?@"Midnight":@"Frost" forState:UIControlStateNormal];
}
- (void)chooseTheme {
    UIAlertController* sheet=[UIAlertController alertControllerWithTitle:@"Тема" message:nil preferredStyle:UIAlertControllerStyleActionSheet];
    for(NSString* theme in @[@"Frost",@"Midnight"])[sheet addAction:[UIAlertAction actionWithTitle:theme style:UIAlertActionStyleDefault handler:^(UIAlertAction* action){[NSUserDefaults.standardUserDefaults setObject:theme forKey:BWThemeKey];[self applyTheme];}]];
    [sheet addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    sheet.popoverPresentationController.sourceView=_themeValue;sheet.popoverPresentationController.sourceRect=_themeValue.bounds;[self presentViewController:sheet animated:YES completion:nil];
}
- (void)greetingChanged{[NSUserDefaults.standardUserDefaults setBool:_greetingSwitch.on forKey:BWGreetingKey];}
- (void)snowChanged{[NSUserDefaults.standardUserDefaults setBool:_snowSwitch.on forKey:BWSnowKey];[self updateSnow];}
- (void)autoChanged {
    if(_autoSwitch.on&&!BWValidGameURL([NSUserDefaults.standardUserDefaults stringForKey:BWGameURLKey])){_autoSwitch.on=NO;[self editGameLinkEnabling:YES];return;}
    [NSUserDefaults.standardUserDefaults setBool:_autoSwitch.on forKey:BWOpenGameKey];
}
- (void)editGameLink{[self editGameLinkEnabling:NO];}
- (void)editGameLinkEnabling:(BOOL)enable {
    UIAlertController* alert=[UIAlertController alertControllerWithTitle:@"Ссылка запуска игры" message:@"Укажи URL, который поддерживает установленная игра. Неподдерживаемую ссылку iOS открыть не сможет." preferredStyle:UIAlertControllerStyleAlert];
    [alert addTextFieldWithConfigurationHandler:^(UITextField* field){field.keyboardType=UIKeyboardTypeURL;field.autocapitalizationType=UITextAutocapitalizationTypeNone;field.autocorrectionType=UITextAutocorrectionTypeNo;field.placeholder=@"Ссылка приложения";field.text=[NSUserDefaults.standardUserDefaults stringForKey:BWGameURLKey];}];
    [alert addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    [alert addAction:[UIAlertAction actionWithTitle:@"Сохранить" style:UIAlertActionStyleDefault handler:^(UIAlertAction* action){
        NSString* value=[alert.textFields.firstObject.text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        if(!BWValidGameURL(value)){[self message:@"Не удалось сохранить" text:@"Нужна корректная ссылка приложения с URL-схемой."];return;}
        [NSUserDefaults.standardUserDefaults setObject:value forKey:BWGameURLKey];if(enable){[NSUserDefaults.standardUserDefaults setBool:YES forKey:BWOpenGameKey];self->_autoSwitch.on=YES;}
        [self->_linkValue setTitle:@"Изменить" forState:UIControlStateNormal];
    }]];
    if([NSUserDefaults.standardUserDefaults stringForKey:BWGameURLKey].length)[alert addAction:[UIAlertAction actionWithTitle:@"Удалить ссылку" style:UIAlertActionStyleDestructive handler:^(UIAlertAction* action){
        [NSUserDefaults.standardUserDefaults removeObjectForKey:BWGameURLKey];[NSUserDefaults.standardUserDefaults setBool:NO forKey:BWOpenGameKey];self->_autoSwitch.on=NO;[self->_linkValue setTitle:@"Указать" forState:UIControlStateNormal];
    }]];
    [self presentViewController:alert animated:YES completion:nil];
}
- (void)message:(NSString*)title text:(NSString*)text {
    UIViewController* presented=self.presentedViewController;
    if(presented){
        if(presented.isBeingDismissed&&presented.transitionCoordinator){
            [presented.transitionCoordinator animateAlongsideTransition:nil completion:^(id<UIViewControllerTransitionCoordinatorContext> context){[self message:title text:text];}];
        }else [self dismissViewControllerAnimated:YES completion:^{[self message:title text:text];}];
        return;
    }
    if(!self.view.window)return;
    UIAlertController* alert=[UIAlertController alertControllerWithTitle:title message:text preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];[self presentViewController:alert animated:YES completion:nil];
}
- (void)openTelegram {[UIApplication.sharedApplication openURL:[NSURL URLWithString:@"https://t.me/gotovoid"] options:@{} completionHandler:nil];}
- (void)setStarting:(BOOL)starting {
    [_start setBusy:starting];_gear.enabled=_home.enabled=_files.enabled=!starting;
    if(!starting)_start.accessibilityLabel=@"Start. Открыть меню BezWrite";
}
- (void)startupFailed:(NSString*)reason {
    _flow.fail(reason.UTF8String?:"Startup failed");[self setStarting:NO];_status.text=reason;_status.textColor=BWColor(1,.53,.53);
    [self message:@"Не удалось запустить" text:reason];
}
- (void)start {
    if(!_visible||self.presentedViewController||!_flow.begin())return;
    [self setStarting:YES];_status.text=@"Проверка ресурсов…";_status.textColor=BWColor(.67,.75,.84);
    const NSUInteger epoch=++_startEpoch;NSURL* profileURL=BWSelectedProfileURL();__weak BWLoaderViewController* weakSelf=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
        NSString* failure=nil;NSNumber* size=nil;NSError* error=nil;
        if(!profileURL||![profileURL getResourceValue:&size forKey:NSURLFileSizeKey error:&error]||!size||size.unsignedLongLongValue>1024*1024)failure=@"Профиль недоступен или превышает 1 МиБ";
        NSData* data=failure?nil:[NSData dataWithContentsOfURL:profileURL options:0 error:&error];
        if(!failure&&(!data||error))failure=@"Не удалось прочитать профиль";
        if(!failure){std::string reason;if(!bezwrite::loadProfile(data,reason))failure=[NSString stringWithUTF8String:reason.c_str()];}
        dispatch_async(dispatch_get_main_queue(),^{
            BWLoaderViewController* strongSelf=weakSelf;if(!strongSelf||strongSelf->_startEpoch!=epoch||!strongSelf->_flow.busy())return;
            if(failure){[strongSelf startupFailed:failure];return;}
            if(!strongSelf->_flow.resourcesReady())return;strongSelf->_status.text=@"Подготовка меню…";
            dispatch_async(dispatch_get_main_queue(),^{
                BWLoaderViewController* owner=weakSelf;if(!owner||owner->_startEpoch!=epoch||!owner->_flow.busy())return;
                BezWriteViewController* menu=[BezWriteViewController new];menu.modalPresentationStyle=UIModalPresentationFullScreen;[menu loadViewIfNeeded];
                if(!menu.isReady){[owner startupFailed:menu.startupError?:@"Не удалось подготовить графику"];return;}
                if(!owner->_flow.menuReady())return;[owner setStarting:NO];owner->_status.text=@"Готово";
                const BOOL greeting=[NSUserDefaults.standardUserDefaults boolForKey:BWGreetingKey]&&!UIAccessibilityIsReduceMotionEnabled();
                [owner presentViewController:menu animated:greeting completion:^{
                    if([NSUserDefaults.standardUserDefaults boolForKey:BWOpenGameKey]){
                        NSString* link=[NSUserDefaults.standardUserDefaults stringForKey:BWGameURLKey];
                        if(BWValidGameURL(link))[UIApplication.sharedApplication openURL:[NSURL URLWithString:link] options:@{} completionHandler:^(BOOL success){
                            if(!success&&menu.view.window&&!menu.isBeingDismissed){UIAlertController* alert=[UIAlertController alertControllerWithTitle:@"Игра не открылась" message:@"iOS не смогла открыть указанную ссылку. Проверь её в настройках лоадера." preferredStyle:UIAlertControllerStyleAlert];[alert addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];[menu presentViewController:alert animated:YES completion:nil];}
                        }];
                    }
                }];
            });
        });
    });
}
- (void)reloadProfiles {
    NSURL* directory=BWProfilesDirectory();NSArray<NSURL*>* files=[NSFileManager.defaultManager contentsOfDirectoryAtURL:directory includingPropertiesForKeys:nil options:NSDirectoryEnumerationSkipsHiddenFiles error:nil];
    NSPredicate* json=[NSPredicate predicateWithBlock:^BOOL(NSURL* url,NSDictionary* bindings){return [url.pathExtension.lowercaseString isEqualToString:@"json"];}];
    _profileFiles=[[(files?:@[]) filteredArrayUsingPredicate:json] sortedArrayUsingComparator:^NSComparisonResult(NSURL* a,NSURL* b){return [a.lastPathComponent compare:b.lastPathComponent];}];[_table reloadData];
}
- (NSInteger)tableView:(UITableView*)tableView numberOfRowsInSection:(NSInteger)section{return NSInteger(_profileFiles.count)+1;}
- (UITableViewCell*)tableView:(UITableView*)tableView cellForRowAtIndexPath:(NSIndexPath*)indexPath {
    UITableViewCell* cell=[tableView dequeueReusableCellWithIdentifier:@"profile"];
    if(!cell)cell=[[UITableViewCell alloc]initWithStyle:UITableViewCellStyleSubtitle reuseIdentifier:@"profile"];
    cell.backgroundColor=UIColor.clearColor;cell.textLabel.textColor=UIColor.whiteColor;cell.detailTextLabel.textColor=BWColor(.58,.65,.74);cell.textLabel.lineBreakMode=NSLineBreakByTruncatingMiddle;
    NSString* selected=[NSUserDefaults.standardUserDefaults stringForKey:BWSelectedProfileKey];
    if(indexPath.row==0){cell.textLabel.text=@"Встроенный профиль";cell.detailTextLabel.text=@"Профиль из комплекта BezWrite";cell.accessoryType=selected.length?UITableViewCellAccessoryNone:UITableViewCellAccessoryCheckmark;}
    else{NSURL* url=_profileFiles[NSUInteger(indexPath.row-1)];NSDictionary* names=[NSUserDefaults.standardUserDefaults dictionaryForKey:BWProfileNamesKey];
        cell.textLabel.text=names[url.lastPathComponent]?:url.lastPathComponent;cell.detailTextLabel.text=@"Импортированный JSON-профиль";cell.accessoryType=[selected isEqualToString:url.lastPathComponent]?UITableViewCellAccessoryCheckmark:UITableViewCellAccessoryNone;}
    return cell;
}
- (void)tableView:(UITableView*)tableView didSelectRowAtIndexPath:(NSIndexPath*)indexPath {
    [tableView deselectRowAtIndexPath:indexPath animated:YES];
    if(indexPath.row==0)[NSUserDefaults.standardUserDefaults removeObjectForKey:BWSelectedProfileKey];
    else [NSUserDefaults.standardUserDefaults setObject:_profileFiles[NSUInteger(indexPath.row-1)].lastPathComponent forKey:BWSelectedProfileKey];
    [_table reloadData];
}
- (BOOL)tableView:(UITableView*)tableView canEditRowAtIndexPath:(NSIndexPath*)indexPath{return indexPath.row>0;}
- (void)tableView:(UITableView*)tableView commitEditingStyle:(UITableViewCellEditingStyle)style forRowAtIndexPath:(NSIndexPath*)indexPath {
    if(style!=UITableViewCellEditingStyleDelete||indexPath.row==0)return;NSURL* url=_profileFiles[NSUInteger(indexPath.row-1)];NSError* error=nil;
    if(![NSFileManager.defaultManager removeItemAtURL:url error:&error]){[self message:@"Не удалось удалить профиль" text:error.localizedDescription];return;}
    if([[NSUserDefaults.standardUserDefaults stringForKey:BWSelectedProfileKey] isEqualToString:url.lastPathComponent])[NSUserDefaults.standardUserDefaults removeObjectForKey:BWSelectedProfileKey];
    NSMutableDictionary* names=[[NSUserDefaults.standardUserDefaults dictionaryForKey:BWProfileNamesKey] mutableCopy]?:[NSMutableDictionary new];[names removeObjectForKey:url.lastPathComponent];[NSUserDefaults.standardUserDefaults setObject:names forKey:BWProfileNamesKey];[self reloadProfiles];
}
- (void)importProfile {
    UIDocumentPickerViewController* picker=[[UIDocumentPickerViewController alloc]initForOpeningContentTypes:@[UTTypeJSON] asCopy:YES];picker.delegate=self;[self presentViewController:picker animated:YES completion:nil];
}
- (void)documentPicker:(UIDocumentPickerViewController*)controller didPickDocumentsAtURLs:(NSArray<NSURL*>*)urls {
    NSURL* url=urls.firstObject;if(!url)return;BOOL scoped=[url startAccessingSecurityScopedResource];
    NSNumber* length=nil;NSError* error=nil;[url getResourceValue:&length forKey:NSURLFileSizeKey error:&error];
    NSData* data=(!error&&length&&length.unsignedLongLongValue<=1024*1024)?[NSData dataWithContentsOfURL:url options:0 error:&error]:nil;
    if(scoped)[url stopAccessingSecurityScopedResource];
    if(!data||error){[self message:@"Не удалось импортировать" text:@"Файл недоступен или превышает 1 МиБ."];return;}
    std::string reason;if(!bezwrite::loadProfile(data,reason)){[self message:@"Неверный профиль" text:[NSString stringWithUTF8String:reason.c_str()]];return;}
    NSURL* directory=BWProfilesDirectory();if(!directory||![NSFileManager.defaultManager createDirectoryAtURL:directory withIntermediateDirectories:YES attributes:nil error:&error]){[self message:@"Ошибка сохранения" text:error.localizedDescription?:@"Папка профилей недоступна"];return;}
    NSString* filename=[NSUUID.UUID.UUIDString stringByAppendingPathExtension:@"json"];
    if(![data writeToURL:[directory URLByAppendingPathComponent:filename] options:NSDataWritingAtomic error:&error]){[self message:@"Ошибка сохранения" text:error.localizedDescription];return;}
    NSMutableDictionary* names=[[NSUserDefaults.standardUserDefaults dictionaryForKey:BWProfileNamesKey] mutableCopy]?:[NSMutableDictionary new];names[filename]=url.lastPathComponent?:@"Профиль";
    [NSUserDefaults.standardUserDefaults setObject:names forKey:BWProfileNamesKey];[NSUserDefaults.standardUserDefaults setObject:filename forKey:BWSelectedProfileKey];[self reloadProfiles];
}
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];_visible=YES;
    if(!_flow.busy()){_flow.reset();[self setStarting:NO];_status.text=@"";}
    if(@available(iOS 16.0,*)){[self setNeedsUpdateOfSupportedInterfaceOrientations];UIWindowScene* scene=self.view.window.windowScene;
        if(scene)[scene requestGeometryUpdateWithPreferences:[[UIWindowSceneGeometryPreferencesIOS alloc]initWithInterfaceOrientations:UIInterfaceOrientationMaskPortrait] errorHandler:^(NSError* error){}];
        else [UIViewController attemptRotationToDeviceOrientation];
    }else [UIViewController attemptRotationToDeviceOrientation];
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];[self updateSnow];
    if(!_greeted&&[NSUserDefaults.standardUserDefaults boolForKey:BWGreetingKey]&&!UIAccessibilityIsReduceMotionEnabled()){_greeted=YES;_hero.alpha=0;_hero.transform=CGAffineTransformMakeTranslation(0,12);
        [UIView animateWithDuration:.5 animations:^{self->_hero.alpha=1;self->_hero.transform=CGAffineTransformIdentity;}];}
}
- (void)viewWillDisappear:(BOOL)animated{[super viewWillDisappear:animated];_visible=NO;[self stopSnow];}
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];_logoMask.frame=_logo.bounds;_snow.frame=self.view.bounds;_snow.emitterPosition=CGPointMake(self.view.bounds.size.width*.5,-12);_snow.emitterSize=CGSizeMake(self.view.bounds.size.width,1);
}
- (void)stopSnow{[_snow removeFromSuperlayer];_snow=nil;}
- (void)updateSnow {
    [self stopSnow];if(!_visible||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||![NSUserDefaults.standardUserDefaults boolForKey:BWSnowKey])return;
    UIGraphicsImageRenderer* renderer=[[UIGraphicsImageRenderer alloc]initWithSize:CGSizeMake(6,6)];
    UIImage* flake=[renderer imageWithActions:^(UIGraphicsImageRendererContext* context){[[UIColor colorWithWhite:1 alpha:.8] setFill];[[UIBezierPath bezierPathWithOvalInRect:CGRectMake(1,1,4,4)] fill];}];
    CAEmitterCell* cell=[CAEmitterCell emitterCell];cell.contents=(__bridge id)flake.CGImage;cell.birthRate=12;cell.lifetime=float(MAX(16,self.view.bounds.size.height/24+5));cell.velocity=24;cell.velocityRange=12;cell.emissionLongitude=M_PI_2;cell.emissionRange=.35;cell.scale=.4;cell.scaleRange=.35;cell.alphaSpeed=-.018;
    _snow=[CAEmitterLayer layer];_snow.frame=self.view.bounds;_snow.emitterPosition=CGPointMake(self.view.bounds.size.width*.5,-12);_snow.emitterSize=CGSizeMake(self.view.bounds.size.width,1);_snow.emitterShape=kCAEmitterLayerLine;_snow.emitterCells=@[cell];
    [self.view.layer insertSublayer:_snow above:_backdrop.layer];
}
- (void)resignActive {
    [self stopSnow];[_hero.layer removeAllAnimations];_hero.alpha=1;_hero.transform=CGAffineTransformIdentity;
    if(_flow.busy()){++_startEpoch;_flow.reset();[self setStarting:NO];_status.text=@"";}
}
- (void)becomeActive{[self updateSnow];}
- (void)dealloc{[NSNotificationCenter.defaultCenter removeObserver:self];[_snow removeFromSuperlayer];}
@end
