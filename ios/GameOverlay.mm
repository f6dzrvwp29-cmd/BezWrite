#import "BezWriteViewController.h"
#import <UIKit/UIKit.h>

// Loaded by the device's existing tweak loader. No remote task-port or injector.
@interface BWGameOverlayWindow:UIWindow
@end
@implementation BWGameOverlayWindow
- (UIView*)hitTest:(CGPoint)point withEvent:(UIEvent*)event {
    UIView* hit=[super hitTest:point withEvent:event];
    BezWriteViewController* controller=(BezWriteViewController*)self.rootViewController;
    if(controller.isMenuVisible)return hit;
    for(UIView* view=hit;view&&view!=self;view=view.superview)
        if([view isKindOfClass:UIControl.class])return hit;
    return nil;
}
@end

static BWGameOverlayWindow* BWGameWindow;
static void BWPresentGameOverlay() {
    if(![NSBundle.mainBundle.bundleIdentifier isEqualToString:@"com.axlebolt.standoff2"])return;
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    if(BWGameWindow)return;
    UIWindowScene* scene=nil;
    for(UIScene* candidate in UIApplication.sharedApplication.connectedScenes)
        if([candidate isKindOfClass:UIWindowScene.class]&&candidate.activationState==UISceneActivationStateForegroundActive) {
            scene=(UIWindowScene*)candidate;break;
        }
    BWGameOverlayWindow* window=scene?[[BWGameOverlayWindow alloc]initWithWindowScene:scene]:
        [[BWGameOverlayWindow alloc]initWithFrame:UIScreen.mainScreen.bounds];
    window.frame=scene?scene.coordinateSpace.bounds:UIScreen.mainScreen.bounds;
    window.backgroundColor=UIColor.clearColor;window.opaque=NO;
    window.windowLevel=UIWindowLevelStatusBar+100;
    BezWriteViewController* controller=[[BezWriteViewController alloc]initWithLocalGame:YES];
    window.rootViewController=controller;[controller loadViewIfNeeded];
    if(!controller.isReady){NSLog(@"BezWrite: %@",controller.startupError);return;}
    BWGameWindow=window;window.hidden=NO;
}

__attribute__((constructor)) static void BWInstallGameOverlay() {
    @autoreleasepool {
        dispatch_async(dispatch_get_main_queue(),^{
            if(![NSBundle.mainBundle.bundleIdentifier isEqualToString:@"com.axlebolt.standoff2"])return;
            [NSNotificationCenter.defaultCenter addObserverForName:UIApplicationDidBecomeActiveNotification
                object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification* note){
                    (void)note;BWPresentGameOverlay();
                }];
            BWPresentGameOverlay();
        });
    }
}
