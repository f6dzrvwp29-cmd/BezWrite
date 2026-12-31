#import <UIKit/UIKit.h>
@interface BezWriteViewController:UIViewController
- (instancetype)initWithLocalGame:(BOOL)localGame;
- (instancetype)initWithHUDDataDirectory:(NSURL*)directory;
- (void)setHostTargetActive:(BOOL)active;
- (void)toggleHUD;
- (void)handleHostTouchAtScreenPoint:(CGPoint)point phase:(UITouchPhase)phase;
- (CGRect)hostButtonScreenRect;
- (void)shutdownHost;
@property(nonatomic,readonly,getter=isMenuVisible)BOOL menuVisible;
@property(nonatomic,readonly)BOOL hideFromCapture;
@property(nonatomic,readonly,getter=isReady)BOOL ready;
@property(nonatomic,copy,readonly)NSString* startupError;
@end
