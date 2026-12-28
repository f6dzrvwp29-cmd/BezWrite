#import <UIKit/UIKit.h>
@interface BezWriteViewController:UIViewController
- (instancetype)initWithLocalGame:(BOOL)localGame;
@property(nonatomic,readonly,getter=isMenuVisible)BOOL menuVisible;
@property(nonatomic,readonly,getter=isReady)BOOL ready;
@property(nonatomic,copy,readonly)NSString* startupError;
@end
