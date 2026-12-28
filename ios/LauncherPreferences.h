#import <Foundation/Foundation.h>
FOUNDATION_EXPORT NSString* const BWSnowKey;
FOUNDATION_EXPORT NSString* const BWGreetingKey;
FOUNDATION_EXPORT NSString* const BWThemeKey;
FOUNDATION_EXPORT NSString* const BWOpenGameKey;
FOUNDATION_EXPORT NSString* const BWGameURLKey;
FOUNDATION_EXPORT NSString* const BWSelectedProfileKey;
FOUNDATION_EXPORT NSString* const BWProfileNamesKey;
FOUNDATION_EXPORT NSURL* BWProfilesDirectory(void);
FOUNDATION_EXPORT NSURL* BWSelectedProfileURL(void);
FOUNDATION_EXPORT BOOL BWValidGameURL(NSString* value);
