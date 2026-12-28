#import <UIKit/UIKit.h>
#import "LoaderViewController.h"
#import "HUDHost.h"
#include <cstring>
@interface BWAppDelegate:UIResponder<UIApplicationDelegate>
@property(nonatomic,strong)UIWindow* window;
@end
@implementation BWAppDelegate
- (BOOL)application:(UIApplication*)app didFinishLaunchingWithOptions:(NSDictionary*)options {
    self.window=[[UIWindow alloc]initWithFrame:UIScreen.mainScreen.bounds];
    self.window.rootViewController=[BWLoaderViewController new];[self.window makeKeyAndVisible];return YES;
}
@end
int main(int argc,char** argv){@autoreleasepool{if(argc>1&&std::strcmp(argv[1],"--bezwrite-hud")==0)return BWRunHUD(argc,argv);return UIApplicationMain(argc,argv,nil,NSStringFromClass(BWAppDelegate.class));}}
