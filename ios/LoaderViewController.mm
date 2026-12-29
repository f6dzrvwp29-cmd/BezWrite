#import "LoaderViewController.h"
#import "Diagnostics.h"
#import "AppearanceStore.hpp"
#import "HUDHost.h"
#include "HUDLaunchFlow.hpp"
#import <QuartzCore/QuartzCore.h>
#include <cmath>

namespace {
bezwrite::Appearance loaderAppearance;
bool loaderSystemLight=false;
NSString* MDLocalized(NSString* ru,NSString* en){return loaderAppearance.language==1?en:ru;}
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
bool MDReduceMotion(){return !bezwrite::appearanceMotionEnabled(loaderAppearance,UIAccessibilityIsReduceMotionEnabled());}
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
- (void)setTitles:(NSArray<NSString*>*)titles;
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
- (void)setTitles:(NSArray<NSString*>*)titles {
    if(titles.count!=_titles.count)return;
    _titles=[titles copy];[self refreshTheme];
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
        config.imagePadding=_compact?8:6;if(!_compact&&_titles.count>2)config.imagePlacement=NSDirectionalRectEdgeTop;config.cornerStyle=UIButtonConfigurationCornerStyleCapsule;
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
- (void)refreshTheme;
- (void)setAnimating:(BOOL)active;
@end
@implementation MDLaunchBackdrop {
    CAGradientLayer* _glow;
    CAGradientLayer* _wash;
    CAShapeLayer* _flower;
    CAShapeLayer* _orbit;
    CAShapeLayer* _dots;
    CAShapeLayer* _texture;
    CAShapeLayer* _orbA;
    CAShapeLayer* _orbB;
    CAShapeLayer* _ring;
    BOOL _animating;
}
- (instancetype)initWithFrame:(CGRect)frame {
    if((self=[super initWithFrame:frame])){
        self.userInteractionEnabled=NO;self.clipsToBounds=YES;
        _wash=[CAGradientLayer layer];_wash.startPoint=CGPointMake(0,0);_wash.endPoint=CGPointMake(1,1);
        _glow=[CAGradientLayer layer];_glow.type=kCAGradientLayerRadial;
        _glow.startPoint=CGPointMake(.5,.5);_glow.endPoint=CGPointMake(1,1);
        _flower=[CAShapeLayer layer];_orbit=[CAShapeLayer layer];_dots=[CAShapeLayer layer];
        _texture=[CAShapeLayer layer];_orbA=[CAShapeLayer layer];_orbB=[CAShapeLayer layer];_ring=[CAShapeLayer layer];
        for(CALayer* layer in @[_wash,_glow,_texture,_orbA,_orbB,_ring,_flower,_orbit,_dots])[self.layer addSublayer:layer];
        [self refreshTheme];
    }return self;
}
- (void)refreshTheme {
    const BOOL light=loaderAppearance.mode==1;const CGFloat strength=light?.14:.28;
    self.backgroundColor=MDColor(0x141218);
    _wash.colors=@[(__bridge id)MDColor(0xD0BCFF,light?.06:.14).CGColor,(__bridge id)MDColor(0x78E5BF,light?.025:.08).CGColor,(__bridge id)UIColor.clearColor.CGColor];
    _glow.colors=@[(__bridge id)MDColor(0xD0BCFF,light?.18:.34).CGColor,(__bridge id)UIColor.clearColor.CGColor];
    _flower.fillColor=MDColor(0xD0BCFF,light?.10:.18).CGColor;
    _orbit.fillColor=UIColor.clearColor.CGColor;_orbit.strokeColor=MDColor(0xD0BCFF,strength).CGColor;_orbit.lineWidth=light?1.5:2;
    _texture.fillColor=UIColor.clearColor.CGColor;_texture.strokeColor=MDColor(0xD0BCFF,light?.10:.22).CGColor;_texture.lineWidth=light?1:1.5;
    _orbA.fillColor=MDColor(0xD0BCFF,light?.10:.24).CGColor;_orbB.fillColor=MDColor(0x78E5BF,light?.07:.18).CGColor;
    _ring.fillColor=UIColor.clearColor.CGColor;_ring.strokeColor=MDColor(0xD0BCFF,light?.16:.30).CGColor;_ring.lineWidth=light?1.5:2;
    _dots.fillColor=MDColor(0xD0BCFF,light?.24:.48).CGColor;
    _wash.hidden=!loaderAppearance.ambient;_glow.hidden=!loaderAppearance.ambient;_dots.hidden=!loaderAppearance.ambient;
    _texture.hidden=!loaderAppearance.ambient;_orbA.hidden=!loaderAppearance.ambient;_orbB.hidden=!loaderAppearance.ambient;_ring.hidden=!loaderAppearance.ambient;
}
- (void)layoutSubviews {
    [super layoutSubviews];[CATransaction begin];[CATransaction setDisableActions:YES];
    CGFloat w=self.bounds.size.width,h=self.bounds.size.height;
    _wash.frame=self.bounds;_glow.frame=CGRectMake(w-350,-110,480,480);
    _flower.bounds=CGRectMake(0,0,290,290);_flower.position=CGPointMake(w+26,105);
    _flower.path=MDFlower(CGPointMake(145,145),140,7).CGPath;
    _orbit.bounds=CGRectMake(0,0,330,330);_orbit.position=CGPointMake(-62,h-160);
    _orbit.path=MDFlower(CGPointMake(165,165),160,5).CGPath;
    _orbA.bounds=CGRectMake(0,0,190,190);_orbA.position=CGPointMake(w*.78,h*.30);_orbA.path=[UIBezierPath bezierPathWithOvalInRect:_orbA.bounds].CGPath;
    _orbB.bounds=CGRectMake(0,0,140,140);_orbB.position=CGPointMake(w*.17,h*.76);_orbB.path=[UIBezierPath bezierPathWithOvalInRect:_orbB.bounds].CGPath;
    _ring.bounds=CGRectMake(0,0,220,220);_ring.position=CGPointMake(w*.76,h*.72);_ring.path=[UIBezierPath bezierPathWithOvalInRect:CGRectInset(_ring.bounds,16,16)].CGPath;
    _texture.frame=self.bounds;UIBezierPath* texture=[UIBezierPath bezierPath];
    for(CGFloat x=-h;x<w+h;x+=42){[texture moveToPoint:CGPointMake(x,0)];[texture addLineToPoint:CGPointMake(x+h,h)];}
    for(CGFloat y=22;y<h;y+=42){[texture moveToPoint:CGPointMake(0,y)];[texture addLineToPoint:CGPointMake(w,y)];}
    _texture.path=texture.CGPath;
    _dots.frame=self.bounds;UIBezierPath* dots=[UIBezierPath bezierPath];
    for(int i=0;i<5;++i){CGFloat x=w-50-(i%2)*18,y=h*.38+i*15;[dots appendPath:[UIBezierPath bezierPathWithOvalInRect:CGRectMake(x,y,2,2)]];}
    _dots.path=dots.CGPath;[CATransaction commit];
}
- (void)setAnimating:(BOOL)active {
    BOOL enabled=active&&bezwrite::appearanceAmbientEnabled(loaderAppearance,UIAccessibilityIsReduceMotionEnabled());
    if(_animating==enabled)return;_animating=enabled;
    for(CALayer* layer in @[_wash,_flower,_orbit,_glow,_dots,_texture,_orbA,_orbB,_ring])[layer removeAllAnimations];
    if(!enabled)return;
    CABasicAnimation* rotate=[CABasicAnimation animationWithKeyPath:@"transform.rotation.z"];
    rotate.fromValue=@0;rotate.toValue=@(2*M_PI);rotate.duration=64;rotate.repeatCount=HUGE_VALF;
    [_flower addAnimation:rotate forKey:@"drift.rotation"];
    CABasicAnimation* drift=[CABasicAnimation animationWithKeyPath:@"transform.translation.y"];
    drift.fromValue=@0;drift.toValue=@16;drift.duration=8;drift.autoreverses=YES;drift.repeatCount=HUGE_VALF;drift.timingFunction=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseInEaseOut];
    [_orbit addAnimation:drift forKey:@"drift.position"];
    CABasicAnimation* breathe=[CABasicAnimation animationWithKeyPath:@"opacity"];
    breathe.fromValue=@.45;breathe.toValue=@1;breathe.duration=5;breathe.autoreverses=YES;breathe.repeatCount=HUGE_VALF;
    [_glow addAnimation:breathe forKey:@"breathe"];[_dots addAnimation:breathe forKey:@"breathe"];
    CAKeyframeAnimation* morph=[CAKeyframeAnimation animationWithKeyPath:@"path"];
    morph.values=@[(__bridge id)MDFlower(CGPointMake(165,165),160,5).CGPath,(__bridge id)MDFlower(CGPointMake(165,165),160,8).CGPath,(__bridge id)MDFlower(CGPointMake(165,165),160,5).CGPath];
    morph.duration=20;morph.repeatCount=HUGE_VALF;morph.calculationMode=kCAAnimationLinear;[_orbit addAnimation:morph forKey:@"shape.morph"];
    CABasicAnimation* ring=[CABasicAnimation animationWithKeyPath:@"transform.rotation.z"];ring.fromValue=@0;ring.toValue=@(-2*M_PI);ring.duration=22;ring.repeatCount=HUGE_VALF;[_ring addAnimation:ring forKey:@"ring.rotation"];
    CAKeyframeAnimation* floatA=[CAKeyframeAnimation animationWithKeyPath:@"transform.translation"];
    floatA.values=@[[NSValue valueWithCGPoint:CGPointZero],[NSValue valueWithCGPoint:CGPointMake(-20,18)],[NSValue valueWithCGPoint:CGPointMake(12,-12)],[NSValue valueWithCGPoint:CGPointZero]];floatA.duration=13;floatA.repeatCount=HUGE_VALF;floatA.calculationMode=kCAAnimationCubicPaced;[_orbA addAnimation:floatA forKey:@"orb.drift"];
    CAKeyframeAnimation* floatB=[floatA copy];floatB.duration=17;[_orbB addAnimation:floatB forKey:@"orb.drift"];
    CABasicAnimation* textureFade=[CABasicAnimation animationWithKeyPath:@"opacity"];textureFade.fromValue=@.35;textureFade.toValue=@1;textureFade.duration=6;textureFade.autoreverses=YES;textureFade.repeatCount=HUGE_VALF;[_texture addAnimation:textureFade forKey:@"texture.breathe"];
}
@end

@interface MDEmblem:UIView
- (void)refreshTheme;
- (void)setAnimating:(BOOL)active;
@end
@implementation MDEmblem {
    UIImageView* _image;
    CAShapeLayer* _halo;
}
- (instancetype)initWithFrame:(CGRect)frame {
    if((self=[super initWithFrame:frame])){
        self.translatesAutoresizingMaskIntoConstraints=NO;self.userInteractionEnabled=NO;
        _halo=[CAShapeLayer layer];[self.layer addSublayer:_halo];
        _image=[[UIImageView alloc]initWithImage:[UIImage imageNamed:@"LoaderIcon"]];
        _image.contentMode=UIViewContentModeScaleAspectFill;_image.layer.cornerRadius=30;_image.layer.cornerCurve=kCACornerCurveContinuous;_image.clipsToBounds=YES;[self addSubview:_image];
        [self.widthAnchor constraintEqualToConstant:108].active=YES;[self.heightAnchor constraintEqualToConstant:108].active=YES;
        [self refreshTheme];
    }return self;
}
- (void)layoutSubviews {
    [super layoutSubviews];_image.frame=self.bounds;_halo.frame=self.bounds;
    _halo.path=[UIBezierPath bezierPathWithRoundedRect:CGRectInset(self.bounds,-7,-7) cornerRadius:36].CGPath;
    self.layer.shadowPath=[UIBezierPath bezierPathWithRoundedRect:self.bounds cornerRadius:30].CGPath;
}
- (void)refreshTheme {
    _halo.fillColor=MDColor(0xD0BCFF,.07).CGColor;_halo.strokeColor=MDColor(0xD0BCFF,.14).CGColor;_halo.lineWidth=1;
    self.layer.shadowColor=MDColor(0xD0BCFF).CGColor;self.layer.shadowRadius=24;self.layer.shadowOffset=CGSizeMake(0,8);self.layer.shadowOpacity=.12;
}
- (void)setAnimating:(BOOL)active {
    [_halo removeAllAnimations];
    if(!active||MDReduceMotion()||!loaderAppearance.ambient)return;
    CABasicAnimation* orbit=[CABasicAnimation animationWithKeyPath:@"transform.rotation.z"];
    orbit.fromValue=@(-.055);orbit.toValue=@.055;orbit.duration=4;orbit.autoreverses=YES;orbit.repeatCount=HUGE_VALF;
    orbit.timingFunction=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseInEaseOut];[_halo addAnimation:orbit forKey:@"halo.tilt"];
}
@end

@interface MDLoadingGlyph:UIView
@property(nonatomic,strong)CAShapeLayer* glyph;
- (void)setRunning:(BOOL)running;
@end
@implementation MDLoadingGlyph
- (instancetype)initWithFrame:(CGRect)frame {
    if((self=[super initWithFrame:frame])){
        self.translatesAutoresizingMaskIntoConstraints=NO;self.userInteractionEnabled=NO;
        _glyph=[CAShapeLayer layer];[self.layer addSublayer:_glyph];
    }return self;
}
- (CGSize)intrinsicContentSize{return CGSizeMake(27,27);}
- (void)layoutSubviews {
    [super layoutSubviews];_glyph.frame=self.bounds;
    _glyph.path=MDFlower(CGPointMake(CGRectGetMidX(self.bounds),CGRectGetMidY(self.bounds)),MIN(self.bounds.size.width,self.bounds.size.height)*.48,6).CGPath;
}
- (void)setRunning:(BOOL)running {
    [_glyph removeAllAnimations];self.hidden=!running;
    if(running&&!MDReduceMotion()){
        CABasicAnimation* rotate=[CABasicAnimation animationWithKeyPath:@"transform.rotation.z"];
        rotate.fromValue=@0;rotate.toValue=@(2*M_PI);rotate.duration=1.6;rotate.repeatCount=HUGE_VALF;[_glyph addAnimation:rotate forKey:@"activity"];
    }
}
@end

@interface MDStartControl:UIControl
- (void)setBusy:(BOOL)busy;
- (void)setLanguageEnglish:(BOOL)english;
- (void)refreshTheme;
- (void)setAnimating:(BOOL)active;
@end
@implementation MDStartControl {
    UILabel* _caption;
    UIImageView* _play;
    MDLoadingGlyph* _activity;
    CAGradientLayer* _sheen;
    BOOL _busy,_motionActive;
    BOOL _languageEnglish;
}
- (instancetype)initWithFrame:(CGRect)frame {
    if((self=[super initWithFrame:frame])){
        self.translatesAutoresizingMaskIntoConstraints=NO;self.clipsToBounds=YES;self.layer.cornerRadius=40;self.layer.cornerCurve=kCACornerCurveContinuous;
        self.accessibilityIdentifier=@"loader.load";self.isAccessibilityElement=YES;self.accessibilityTraits=UIAccessibilityTraitButton;
        _sheen=[CAGradientLayer layer];_sheen.startPoint=CGPointMake(0,.5);_sheen.endPoint=CGPointMake(1,.5);[self.layer addSublayer:_sheen];
        _caption=MDLabel(@"Load",27,UIFontWeightSemibold,MDColor(0x381E72));
        _play=[[UIImageView alloc]initWithImage:[UIImage systemImageNamed:@"play.fill" withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:20 weight:UIImageSymbolWeightSemibold]]];
        _activity=[MDLoadingGlyph new];_activity.hidden=YES;
        UIStackView* row=[[UIStackView alloc]initWithArrangedSubviews:@[_activity,_play,_caption]];row.translatesAutoresizingMaskIntoConstraints=NO;row.spacing=12;row.alignment=UIStackViewAlignmentCenter;row.userInteractionEnabled=NO;[self addSubview:row];
        [NSLayoutConstraint activateConstraints:@[[row.centerXAnchor constraintEqualToAnchor:self.centerXAnchor],[row.centerYAnchor constraintEqualToAnchor:self.centerYAnchor],[row.topAnchor constraintGreaterThanOrEqualToAnchor:self.topAnchor constant:14],[row.bottomAnchor constraintLessThanOrEqualToAnchor:self.bottomAnchor constant:-14],[row.leadingAnchor constraintGreaterThanOrEqualToAnchor:self.leadingAnchor constant:20],[row.trailingAnchor constraintLessThanOrEqualToAnchor:self.trailingAnchor constant:-20]]];
        [self refreshTheme];[self setBusy:NO];
    }return self;
}
- (void)layoutSubviews {[super layoutSubviews];[CATransaction begin];[CATransaction setDisableActions:YES];_sheen.frame=CGRectMake(-self.bounds.size.width,0,self.bounds.size.width,self.bounds.size.height);[CATransaction commit];}
- (void)refreshTheme {
    self.backgroundColor=MDColor(0xD0BCFF);_caption.textColor=MDColor(0x381E72);_play.tintColor=MDColor(0x381E72);_activity.glyph.fillColor=MDColor(0x381E72).CGColor;
    _sheen.colors=@[(__bridge id)UIColor.clearColor.CGColor,(__bridge id)MDColor(0x381E72,.08).CGColor,(__bridge id)UIColor.clearColor.CGColor];
}
- (void)setAnimating:(BOOL)active {
    _motionActive=active;[_sheen removeAllAnimations];[_activity setRunning:active&&_busy];
    if(!active||MDReduceMotion()||_busy)return;
    CAKeyframeAnimation* sweep=[CAKeyframeAnimation animationWithKeyPath:@"transform.translation.x"];
    CGFloat width=MAX(self.bounds.size.width,320);
    sweep.values=@[@0,@(width*2.2),@(width*2.2)];sweep.keyTimes=@[@0,@.38,@1];sweep.duration=7;sweep.repeatCount=HUGE_VALF;
    [_sheen addAnimation:sweep forKey:@"load.sheen"];
}
- (void)setHighlighted:(BOOL)highlighted {
    [super setHighlighted:highlighted];
    [UIView animateWithDuration:MDReduceMotion()?0:.34 delay:0 usingSpringWithDamping:.62 initialSpringVelocity:.4 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction animations:^{
        self.transform=highlighted?CGAffineTransformMakeScale(.968,.968):CGAffineTransformIdentity;
        self.layer.cornerRadius=highlighted?28:40;
    } completion:nil];
}
- (void)rippleAt:(CGPoint)point {
    if(MDReduceMotion())return;
    CGFloat radius=MAX(self.bounds.size.width,self.bounds.size.height);
    CAShapeLayer* ripple=[CAShapeLayer layer];ripple.bounds=CGRectMake(0,0,radius*2,radius*2);ripple.position=point;
    ripple.path=[UIBezierPath bezierPathWithOvalInRect:ripple.bounds].CGPath;ripple.fillColor=MDColor(0x381E72,.13).CGColor;[self.layer insertSublayer:ripple above:_sheen];
    CABasicAnimation* scale=[CABasicAnimation animationWithKeyPath:@"transform.scale"];scale.fromValue=@.02;scale.toValue=@1;
    CABasicAnimation* fade=[CABasicAnimation animationWithKeyPath:@"opacity"];fade.fromValue=@1;fade.toValue=@0;
    CAAnimationGroup* group=[CAAnimationGroup animation];group.animations=@[scale,fade];group.duration=.65;
    ripple.opacity=0;[CATransaction begin];[CATransaction setCompletionBlock:^{[ripple removeFromSuperlayer];}];[ripple addAnimation:group forKey:@"press.ripple"];[CATransaction commit];
}
- (BOOL)beginTracking:(UITouch*)touch withEvent:(UIEvent*)event {if(!self.enabled)return NO;self.highlighted=YES;[self rippleAt:[touch locationInView:self]];return YES;}
- (BOOL)continueTracking:(UITouch*)touch withEvent:(UIEvent*)event {self.highlighted=CGRectContainsPoint(self.bounds,[touch locationInView:self]);return YES;}
- (void)endTracking:(UITouch*)touch withEvent:(UIEvent*)event {self.highlighted=NO;}
- (void)cancelTrackingWithEvent:(UIEvent*)event {self.highlighted=NO;}
- (BOOL)accessibilityActivate {if(!self.enabled)return NO;[self sendActionsForControlEvents:UIControlEventTouchUpInside];return YES;}
- (void)setBusy:(BOOL)busy {
    _busy=busy;self.enabled=!busy;_play.hidden=busy;_caption.text=busy?(_languageEnglish?@"Loading":@"Загрузка"): @"Load";
    self.accessibilityLabel=busy?(_languageEnglish?@"Operation in progress":@"Операция выполняется"):(_languageEnglish?@"Load. Launch Standoff 2":@"Load. Запустить Standoff 2");
    self.accessibilityTraits=UIAccessibilityTraitButton|(busy?UIAccessibilityTraitNotEnabled:0);[self setAnimating:_motionActive];
}
- (void)setLanguageEnglish:(BOOL)english {
    _languageEnglish=english;[self setBusy:_busy];
}
@end

@interface BWLoaderViewController()
@end
@implementation BWLoaderViewController {
    MDLaunchBackdrop* _backdrop;
    MDEmblem* _emblem;
    bezwrite::Appearance _appearance;
    MDPillSelector* _tabs;
    UIScrollView* _launchScroll;
    UIScrollView* _themeScroll;
    UIStackView* _hero;
    UIStackView* _status;
    MDAccentPicker* _themePalette;
    MDPillSelector* _themeMode;
    MDPillSelector* _language;
    UISwitch* _ambient;
    UILabel* _appearanceStatus;
    UILabel* _eyebrow;
    UILabel* _subtitle;
    UILabel* _themeTitleLabel;
    UILabel* _themeHintLabel;
    UILabel* _accentLabel;
    UILabel* _modeLabel;
    UILabel* _languageLabel;
    UILabel* _motionHintLabel;
    UILabel* _ambientLabel;
    UILabel* _stageTitle;
    UILabel* _stageDetail;
    MDStartControl* _start;
    UIButton* _more;
    bezwrite::HUDLaunchFlow _hudFlow;
    BOOL _launchPending,_exportPending,_visible,_didEnter;
    NSUInteger _startEpoch;
}
- (BOOL)prefersStatusBarHidden{return NO;}
- (UIStatusBarStyle)preferredStatusBarStyle{return _appearance.mode==1?UIStatusBarStyleDarkContent:UIStatusBarStyleLightContent;}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations{return UIInterfaceOrientationMaskPortrait;}
- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation{return UIInterfaceOrientationPortrait;}
- (void)mountStack:(UIStackView*)stack inScroll:(UIScrollView*)scroll {
    [scroll addSubview:stack];
    [NSLayoutConstraint activateConstraints:@[[stack.leadingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.leadingAnchor constant:26],[stack.trailingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.trailingAnchor constant:-26],[stack.topAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.topAnchor constant:22],[stack.bottomAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.bottomAnchor constant:-28],[stack.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor constant:-52]]];
}
- (void)viewDidLoad {
    [super viewDidLoad];_appearance=bezwrite::loadAppearance();loaderAppearance=_appearance;
    _backdrop=[MDLaunchBackdrop new];_backdrop.frame=self.view.bounds;_backdrop.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;[self.view addSubview:_backdrop];
    _more=[UIButton buttonWithType:UIButtonTypeSystem];_more.translatesAutoresizingMaskIntoConstraints=NO;_more.showsMenuAsPrimaryAction=YES;
    UIButtonConfiguration* moreConfig=[UIButtonConfiguration tintedButtonConfiguration];moreConfig.title=@"Меню";moreConfig.image=[UIImage systemImageNamed:@"ellipsis.circle.fill" withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:20 weight:UIImageSymbolWeightSemibold]];moreConfig.imagePlacement=NSDirectionalRectEdgeLeading;moreConfig.imagePadding=6;moreConfig.contentInsets=NSDirectionalEdgeInsetsMake(10,14,10,14);moreConfig.cornerStyle=UIButtonConfigurationCornerStyleCapsule;_more.configuration=moreConfig;
    _more.accessibilityLabel=@"Меню действий";_more.accessibilityIdentifier=@"loader.more";[self.view addSubview:_more];
    _tabs=[[MDPillSelector alloc]initWithTitles:@[MDLocalized(@"Запуск",@"Launch"),MDLocalized(@"Настройки",@"Settings")] symbols:@[@"play.fill",@"gearshape.fill"] compact:YES];
    _tabs.accessibilityIdentifier=@"loader.navigation";[_tabs addTarget:self action:@selector(switchTab) forControlEvents:UIControlEventValueChanged];[self.view addSubview:_tabs];
    _launchScroll=[UIScrollView new];_themeScroll=[UIScrollView new];
    for(UIScrollView* scroll in @[_launchScroll,_themeScroll]){
        scroll.translatesAutoresizingMaskIntoConstraints=NO;scroll.showsVerticalScrollIndicator=NO;scroll.alwaysBounceVertical=YES;[self.view addSubview:scroll];
    }
    _themeScroll.hidden=YES;
    NSLayoutConstraint* navigationWidth=[_tabs.widthAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.widthAnchor multiplier:.80];navigationWidth.priority=UILayoutPriorityDefaultHigh;
    [NSLayoutConstraint activateConstraints:@[[_more.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor constant:4],[_more.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-22],[_more.widthAnchor constraintGreaterThanOrEqualToConstant:92],[_more.heightAnchor constraintGreaterThanOrEqualToConstant:48],[_tabs.centerXAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.centerXAnchor],navigationWidth,[_tabs.widthAnchor constraintLessThanOrEqualToConstant:360],[_tabs.leadingAnchor constraintGreaterThanOrEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor constant:22],[_tabs.trailingAnchor constraintLessThanOrEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-22],[_tabs.bottomAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.bottomAnchor constant:-12],[_tabs.heightAnchor constraintGreaterThanOrEqualToConstant:72]]];
    for(UIScrollView* scroll in @[_launchScroll,_themeScroll])[NSLayoutConstraint activateConstraints:@[[scroll.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor],[scroll.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor],[scroll.topAnchor constraintEqualToAnchor:_more.bottomAnchor constant:4],[scroll.bottomAnchor constraintEqualToAnchor:_tabs.topAnchor constant:-14]]];

    _emblem=[MDEmblem new];UIView* markRow=[UIView new];markRow.translatesAutoresizingMaskIntoConstraints=NO;[markRow.heightAnchor constraintEqualToConstant:108].active=YES;[markRow addSubview:_emblem];
    [NSLayoutConstraint activateConstraints:@[[_emblem.leadingAnchor constraintEqualToAnchor:markRow.leadingAnchor],[_emblem.centerYAnchor constraintEqualToAnchor:markRow.centerYAnchor]]];
    _eyebrow=MDText(@"ПАНЕЛЬ ЗАПУСКА",11,UIFontWeightSemibold,0xCAC4D0);
    UILabel* title=MDText(@"BezWrite",46,UIFontWeightBold,0xE6E0E9);title.adjustsFontSizeToFitWidth=YES;title.minimumScaleFactor=.6;title.numberOfLines=1;
    _subtitle=MDText(@"Запуск Standoff 2",19,UIFontWeightRegular,0xCAC4D0);
    UIStackView* heading=MDColumn(@[_eyebrow,title,_subtitle],8);[heading setCustomSpacing:10 afterView:_eyebrow];
    _start=[MDStartControl new];[_start.heightAnchor constraintGreaterThanOrEqualToConstant:82].active=YES;[_start addTarget:self action:@selector(start) forControlEvents:UIControlEventTouchUpInside];
    _stageTitle=MDText(@"",16,UIFontWeightSemibold,0xE6E0E9);_stageDetail=MDText(@"",13,UIFontWeightRegular,0xCAC4D0);
    _status=MDColumn(@[_stageTitle,_stageDetail],5);_status.hidden=YES;_status.accessibilityIdentifier=@"loader.status";
    _hero=MDColumn(@[markRow,heading,_start,_status],32);[_hero setCustomSpacing:38 afterView:heading];[_hero setCustomSpacing:18 afterView:_start];
    UIView* launchContent=[UIView new];launchContent.translatesAutoresizingMaskIntoConstraints=NO;[_launchScroll addSubview:launchContent];[launchContent addSubview:_hero];
    [NSLayoutConstraint activateConstraints:@[[launchContent.leadingAnchor constraintEqualToAnchor:_launchScroll.contentLayoutGuide.leadingAnchor],[launchContent.trailingAnchor constraintEqualToAnchor:_launchScroll.contentLayoutGuide.trailingAnchor],[launchContent.topAnchor constraintEqualToAnchor:_launchScroll.contentLayoutGuide.topAnchor],[launchContent.bottomAnchor constraintEqualToAnchor:_launchScroll.contentLayoutGuide.bottomAnchor],[launchContent.widthAnchor constraintEqualToAnchor:_launchScroll.frameLayoutGuide.widthAnchor],[launchContent.heightAnchor constraintGreaterThanOrEqualToAnchor:_launchScroll.frameLayoutGuide.heightAnchor],[_hero.leadingAnchor constraintEqualToAnchor:launchContent.leadingAnchor constant:28],[_hero.trailingAnchor constraintEqualToAnchor:launchContent.trailingAnchor constant:-28],[_hero.topAnchor constraintEqualToAnchor:launchContent.topAnchor constant:42],[_hero.bottomAnchor constraintLessThanOrEqualToAnchor:launchContent.bottomAnchor constant:-24]]];
    NSLayoutConstraint* fill=[launchContent.heightAnchor constraintEqualToAnchor:_launchScroll.frameLayoutGuide.heightAnchor];fill.priority=UILayoutPriorityDefaultLow;fill.active=YES;

    _themeTitleLabel=MDText(MDLocalized(@"Настройки",@"Settings"),36,UIFontWeightBold,0xE6E0E9);
    _themeHintLabel=MDText(MDLocalized(@"Цвет, язык и выразительное движение.",@"Color, language and expressive motion."),15,UIFontWeightRegular,0xCAC4D0);
    _themePalette=[MDAccentPicker new];_themePalette.selectedSegmentIndex=_appearance.palette;_themePalette.accessibilityIdentifier=@"loader.accent";
    _themeMode=[[MDPillSelector alloc]initWithTitles:@[@"OLED",MDLocalized(@"Светлая",@"Light")] symbols:@[@"circle.lefthalf.filled",@"sun.max.fill"] compact:NO];_themeMode.selectedSegmentIndex=_appearance.mode;
    _language=[[MDPillSelector alloc]initWithTitles:@[@"Русский",@"English"] symbols:@[@"character.book.closed",@"character.book.closed.fill"] compact:NO];_language.selectedSegmentIndex=_appearance.language;_language.accessibilityIdentifier=@"loader.language";
    for(UIControl* control in @[_themePalette,_themeMode,_language]){[control.heightAnchor constraintGreaterThanOrEqualToConstant:48].active=YES;[control addTarget:self action:@selector(themeChanged:) forControlEvents:UIControlEventValueChanged];}
    _themeMode.accessibilityIdentifier=@"loader.mode";
    _ambient=[UISwitch new];_ambient.on=_appearance.ambient;_ambient.accessibilityLabel=MDLocalized(@"Фоновые эффекты",@"Background effects");_ambient.accessibilityIdentifier=@"loader.ambient";[_ambient addTarget:self action:@selector(themeChanged:) forControlEvents:UIControlEventValueChanged];
    _ambientLabel=MDText(MDLocalized(@"Фоновые эффекты",@"Background effects"),16,UIFontWeightMedium,0xE6E0E9);
    UIStackView* ambientRow=[[UIStackView alloc]initWithArrangedSubviews:@[_ambientLabel,_ambient]];ambientRow.spacing=12;ambientRow.alignment=UIStackViewAlignmentCenter;
    _appearanceStatus=MDText(@"",12,UIFontWeightRegular,0xF2B8B5);_appearanceStatus.hidden=YES;
    NSString* version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"]?:@"";
    _accentLabel=MDText(MDLocalized(@"Акцент",@"Accent"),16,UIFontWeightSemibold,0xE6E0E9);
    _modeLabel=MDText(MDLocalized(@"Тема",@"Theme"),16,UIFontWeightSemibold,0xE6E0E9);
    _languageLabel=MDText(MDLocalized(@"Язык",@"Language"),16,UIFontWeightSemibold,0xE6E0E9);
    _motionHintLabel=MDText(MDLocalized(@"Анимации учитывают настройку уменьшения движения iOS.",@"Animations respect iOS Reduce Motion."),12,UIFontWeightRegular,0xCAC4D0);
    [self mountStack:MDColumn(@[MDColumn(@[_themeTitleLabel,_themeHintLabel],8),MDCard(@[_accentLabel,_themePalette]),MDCard(@[_modeLabel,_themeMode]),MDCard(@[_languageLabel,_language]),MDCard(@[ambientRow,_motionHintLabel]),_appearanceStatus,MDText([@"BezWrite · " stringByAppendingString:version],12,UIFontWeightRegular,0x938F99)],20) inScroll:_themeScroll];
    [self applyAppearance];
    NSNotificationCenter* center=NSNotificationCenter.defaultCenter;
    [center addObserver:self selector:@selector(resignActive) name:UIApplicationWillResignActiveNotification object:nil];
    [center addObserver:self selector:@selector(updateMotion) name:UIApplicationDidBecomeActiveNotification object:nil];
    [center addObserver:self selector:@selector(updateMotion) name:UIAccessibilityReduceMotionStatusDidChangeNotification object:nil];
}
- (void)refreshActions {
    __weak BWLoaderViewController* weakSelf=self;
    UIAction* logs=[UIAction actionWithTitle:@"Поделиться логом" image:[UIImage systemImageNamed:@"doc.text.magnifyingglass"] identifier:@"loader.logs" handler:^(UIAction* action){[weakSelf shareDiagnosticLog];}];
    logs.attributes=_launchPending||_exportPending?UIMenuElementAttributesDisabled:0;
    UIAction* stop=[UIAction actionWithTitle:_launchPending?@"Отменить запуск":@"Остановить HUD" image:[UIImage systemImageNamed:@"stop.circle"] identifier:@"loader.stop" handler:^(UIAction* action){[weakSelf stopHUD];}];
    UIAction* community=[UIAction actionWithTitle:@"@BezWrite" image:[UIImage systemImageNamed:@"paperplane"] identifier:nil handler:^(UIAction* action){[UIApplication.sharedApplication openURL:[NSURL URLWithString:@"https://t.me/BezWrite"] options:@{} completionHandler:nil];}];
    community.attributes=_launchPending?UIMenuElementAttributesDisabled:0;
    _more.menu=[UIMenu menuWithTitle:@"BezWrite" children:@[logs,stop,community]];
}
- (void)updateMotion {
    BOOL active=_visible&&UIApplication.sharedApplication.applicationState==UIApplicationStateActive;
    if(MDReduceMotion()&&_hero.arrangedSubviews.count>1){
        for(UIView* view in @[_emblem,_hero.arrangedSubviews[1],_start,_tabs,_launchScroll,_themeScroll]){[view.layer removeAllAnimations];view.alpha=1;view.transform=CGAffineTransformIdentity;}
    }
    [_backdrop setAnimating:active];[_emblem setAnimating:active];[_start setAnimating:active];
}
- (void)applyAppearance {
    loaderAppearance=_appearance;loaderSystemLight=_appearance.mode==1;
    const BOOL english=_appearance.language==1;
    _eyebrow.text=english?@"LAUNCH PANEL":@"ПАНЕЛЬ ЗАПУСКА";
    _subtitle.text=english?@"Launch Standoff 2":@"Запуск Standoff 2";
    _themeTitleLabel.text=english?@"Settings":@"Настройки";
    _themeHintLabel.text=english?@"Color, language and expressive motion.":@"Цвет, язык и выразительное движение.";
    _accentLabel.text=english?@"Accent":@"Акцент";_modeLabel.text=english?@"Theme":@"Тема";_languageLabel.text=english?@"Language":@"Язык";
    _ambientLabel.text=english?@"Background effects":@"Фоновые эффекты";_motionHintLabel.text=english?@"Animations respect iOS Reduce Motion.":@"Анимации учитывают настройку уменьшения движения iOS.";
    [_start setLanguageEnglish:english];
    UIUserInterfaceStyle style=_appearance.mode==1?UIUserInterfaceStyleLight:UIUserInterfaceStyleDark;
    if(self.overrideUserInterfaceStyle!=style)self.overrideUserInterfaceStyle=style;
    MDApplyTheme(self.view);[_backdrop setAnimating:NO];[_backdrop refreshTheme];[_emblem refreshTheme];[_start refreshTheme];
    [_tabs refreshTheme];[_themePalette refreshTheme];[_themeMode refreshTheme];[_language refreshTheme];
    _ambient.onTintColor=MDColor(0xD0BCFF);_more.tintColor=MDColor(0xD0BCFF);UIButtonConfiguration* themedMore=[_more.configuration copy];themedMore.baseForegroundColor=MDColor(0xD0BCFF);UIBackgroundConfiguration* moreBackground=[UIBackgroundConfiguration clearConfiguration];moreBackground.backgroundColor=MDColor(0x211F26);moreBackground.cornerRadius=24;themedMore.background=moreBackground;_more.configuration=themedMore;
    [self refreshActions];[self updateMotion];[self setNeedsStatusBarAppearanceUpdate];
}
- (void)themeChanged:(UIControl*)sender {
    _appearance.palette=int(_themePalette.selectedSegmentIndex);_appearance.mode=int(_themeMode.selectedSegmentIndex);_appearance.motion=2;_appearance.ambient=_ambient.on;
    _appearance.language=int(_language.selectedSegmentIndex);
    loaderAppearance=_appearance;
    [_tabs setTitles:@[MDLocalized(@"Запуск",@"Launch"),MDLocalized(@"Настройки",@"Settings")]];
    NSError* error=nil;BOOL saved=bezwrite::saveAppearance(_appearance,nil,&error);
    _appearanceStatus.hidden=saved;_appearanceStatus.text=saved?@"":@"Не удалось сохранить оформление. Подробности доступны в журнале.";
    if(!bezwrite::appearanceMotionEnabled(_appearance,UIAccessibilityIsReduceMotionEnabled())){[self applyAppearance];return;}
    [UIView transitionWithView:self.view duration:.28 options:UIViewAnimationOptionTransitionCrossDissolve|UIViewAnimationOptionAllowAnimatedContent animations:^{[self applyAppearance];} completion:nil];
}
- (void)traitCollectionDidChange:(UITraitCollection*)previous {
    [super traitCollectionDidChange:previous];if(_backdrop&&[self.traitCollection hasDifferentColorAppearanceComparedToTraitCollection:previous])[self applyAppearance];
}
- (void)switchTab {
    UIView* incoming=_tabs.selectedSegmentIndex==0?_launchScroll:_themeScroll;
    _launchScroll.hidden=incoming!=_launchScroll;_themeScroll.hidden=incoming!=_themeScroll;
    if(!MDReduceMotion()){
        incoming.alpha=0;incoming.transform=CGAffineTransformMakeTranslation(0,12);
        [UIView animateWithDuration:.42 delay:0 usingSpringWithDamping:.84 initialSpringVelocity:0 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction animations:^{incoming.alpha=1;incoming.transform=CGAffineTransformIdentity;} completion:nil];
    }
    UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification,incoming);
}
- (void)setBusy:(BOOL)busy {
    [_start setBusy:busy];_tabs.enabled=!busy&&!_exportPending;_more.enabled=!_exportPending;[self refreshActions];[self updateMotion];
}
- (void)showStatus:(NSString*)title detail:(NSString*)detail failed:(BOOL)failed {
    _stageTitle.text=title;_stageDetail.text=detail;MDSetLabelColor(_stageTitle,failed?0xF2B8B5:0xE6E0E9);MDSetLabelColor(_stageDetail,failed?0xF2B8B5:0xCAC4D0);
    _status.hidden=NO;
    [UIView animateWithDuration:MDReduceMotion()?0:.28 animations:^{[self.view layoutIfNeeded];}];
    if(failed)UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification,title);
}
- (void)shareDiagnosticLog {
    if(!_visible||self.presentedViewController||_launchPending||_exportPending)return;
    _exportPending=YES;[_start setBusy:YES];_tabs.enabled=NO;_more.enabled=NO;BWDiagnosticEvent(@"export.request",@"User requested a diagnostic snapshot");
    __weak BWLoaderViewController* weakSelf=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        NSError* error=nil;NSURL* url=BWDiagnosticsSnapshot(&error);NSString* fallback=url?nil:BWDiagnosticsText();
        dispatch_async(dispatch_get_main_queue(),^{
            BWLoaderViewController* owner=weakSelf;if(!owner)return;owner->_exportPending=NO;[owner setBusy:owner->_launchPending];
            if(!owner->_visible||owner.presentedViewController||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
            UIActivityViewController* share=[[UIActivityViewController alloc]initWithActivityItems:@[url?:fallback?:@"BezWrite: diagnostic report unavailable"] applicationActivities:nil];
            share.popoverPresentationController.sourceView=owner->_more;share.popoverPresentationController.sourceRect=owner->_more.bounds;
            [owner presentViewController:share animated:!MDReduceMotion() completion:nil];
        });
    });
}
- (void)stopHUD {
    ++_startEpoch;_launchPending=NO;BWStopHUD();_hudFlow.reset();[self setBusy:NO];
    [self showStatus:@"Остановка HUD" detail:@"Запрос завершения отправлен." failed:NO];
}
- (void)start {
    if(!_visible||self.presentedViewController||_launchPending||_exportPending||!_hudFlow.begin())return;
    BWDiagnosticEvent(@"loader.start",@"Load pressed");NSURL* game=[NSURL URLWithString:@"standoff2://"];
    if(![UIApplication.sharedApplication canOpenURL:game]){
        _hudFlow.fail("Игра недоступна");[self showStatus:@"Игра недоступна" detail:@"iOS не нашла установленный Standoff 2." failed:YES];return;
    }
    _launchPending=YES;[self setBusy:YES];[self showStatus:@"Подготавливаем HUD" detail:@"Ожидаем подтверждения готовности." failed:NO];
    const NSUInteger epoch=++_startEpoch;__weak BWLoaderViewController* weakSelf=self;
    BWStartHUD(^(BOOL ready,NSString* message){
        BWDiagnosticEvent(ready?@"loader.hud-ready":@"loader.hud-failed",message);
        BWLoaderViewController* owner=weakSelf;if(!owner||owner->_startEpoch!=epoch)return;
        if(!ready||!owner->_visible){
            BWStopHUD();owner->_hudFlow.fail(message.UTF8String?:"HUD startup failed");owner->_launchPending=NO;[owner setBusy:NO];
            [owner showStatus:@"HUD не запущен" detail:message failed:YES];return;
        }
        if(!owner->_hudFlow.hostReady()||!owner->_hudFlow.mayOpenGame())return;
        [owner showStatus:@"Открываем Standoff 2" detail:@"HUD подтвердил готовность." failed:NO];
        [UIApplication.sharedApplication openURL:game options:@{} completionHandler:^(BOOL success){
            BWDiagnosticEvent(@"loader.open-game",success?@"accepted":@"rejected");
            dispatch_async(dispatch_get_main_queue(),^{
                BWLoaderViewController* current=weakSelf;if(!current||current->_startEpoch!=epoch)return;
                if(!current->_hudFlow.gameOpened(success))return;
                current->_launchPending=NO;[current setBusy:NO];if(!success)BWStopHUD();
                [current showStatus:success?@"Запрос открытия принят":@"Игра не открылась" detail:success?@"Статус подключения отображается в HUD.":@"iOS отклонила открытие Standoff 2. HUD остановлен." failed:!success];
            });
        }];
    });
}
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];_visible=YES;
    if(@available(iOS 16.0,*)){
        [self setNeedsUpdateOfSupportedInterfaceOrientations];UIWindowScene* scene=self.view.window.windowScene;
        if(scene)[scene requestGeometryUpdateWithPreferences:[[UIWindowSceneGeometryPreferencesIOS alloc]initWithInterfaceOrientations:UIInterfaceOrientationMaskPortrait] errorHandler:^(NSError* error){}];
    }else [UIViewController attemptRotationToDeviceOrientation];
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];[self updateMotion];
    if(_didEnter||MDReduceMotion())return;_didEnter=YES;
    NSArray<UIView*>* views=@[_emblem,_hero.arrangedSubviews[1],_start,_tabs];
    [views enumerateObjectsUsingBlock:^(UIView* view,NSUInteger index,BOOL* stop){
        view.alpha=0;view.transform=CGAffineTransformMakeTranslation(0,18);
        [UIView animateWithDuration:.65 delay:.06*index usingSpringWithDamping:.82 initialSpringVelocity:0 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction animations:^{view.alpha=1;view.transform=CGAffineTransformIdentity;} completion:nil];
    }];
}
- (void)viewWillDisappear:(BOOL)animated {
    [super viewWillDisappear:animated];_visible=NO;[self updateMotion];
}
- (void)resignActive {
    if(_launchPending&&_hudFlow.busy()&&!_hudFlow.mayOpenGame()){
        ++_startEpoch;_launchPending=NO;_hudFlow.reset();BWStopHUD();[self setBusy:NO];
        [self showStatus:@"Запуск отменён" detail:@"Приложение потеряло активность до готовности HUD." failed:NO];
    }
    [_backdrop setAnimating:NO];[_emblem setAnimating:NO];[_start setAnimating:NO];
}
- (void)dealloc {[NSNotificationCenter.defaultCenter removeObserver:self];}
@end
