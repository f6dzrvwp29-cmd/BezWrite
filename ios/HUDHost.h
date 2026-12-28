#import <UIKit/UIKit.h>
void BWStartHUD(void (^completion)(BOOL ready,NSString* message));
void BWStopHUD(void);
int BWRunHUD(int argc,char** argv);
