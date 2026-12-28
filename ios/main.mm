#import <UIKit/UIKit.h>
#import "LoaderViewController.h"
#import "HUDHost.h"
#import "Diagnostics.h"
#include <cstring>
@interface BWAppDelegate:UIResponder<UIApplicationDelegate>
@property(nonatomic,strong)UIWindow* window;
@end
@implementation BWAppDelegate
- (BOOL)application:(UIApplication*)app didFinishLaunchingWithOptions:(NSDictionary*)options {
    BWDiagnosticEvent(@"app.didFinishLaunching",@"Creating loader");
    self.window=[[UIWindow alloc]initWithFrame:UIScreen.mainScreen.bounds];
    self.window.rootViewController=[BWLoaderViewController new];[self.window makeKeyAndVisible];return YES;
}
- (void)applicationDidEnterBackground:(UIApplication*)app {BWDiagnosticEvent(@"app.background",@"");}
- (void)applicationWillEnterForeground:(UIApplication*)app {BWDiagnosticEvent(@"app.foreground",@"");}
@end
int main(int argc,char** argv){@autoreleasepool{if(argc>1&&std::strcmp(argv[1],"--bezwrite-hud")==0)return BWRunHUD(argc,argv);BWDiagnosticsInitialize(@"app",nil,-1);return UIApplicationMain(argc,argv,nil,NSStringFromClass(BWAppDelegate.class));}}

