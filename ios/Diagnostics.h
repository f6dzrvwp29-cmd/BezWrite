#pragma once
#import <Foundation/Foundation.h>

// An inherited descriptor keeps HUD logging independent of its container access.
void BWDiagnosticsInitialize(NSString* role,NSURL* preferredDataDirectory,int inheritedDescriptor);
void BWDiagnosticEvent(NSString* stage,NSString* detail);
void BWDiagnosticsCaptureSystemLog(void);
int BWDiagnosticsCreateHUDLog(void);
NSURL* BWDiagnosticsSnapshot(NSError** error);
NSString* BWDiagnosticsText(void);
