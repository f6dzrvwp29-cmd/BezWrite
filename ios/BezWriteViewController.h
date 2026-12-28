#import <UIKit/UIKit.h>
@interface BezWriteViewController:UIViewController
@property(nonatomic,readonly,getter=isReady)BOOL ready;
@property(nonatomic,copy,readonly)NSString* startupError;
@end
