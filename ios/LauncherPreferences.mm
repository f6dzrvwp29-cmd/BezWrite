#import "LauncherPreferences.h"
NSString* const BWSnowKey=@"BezWrite.Loader.Snow";
NSString* const BWGreetingKey=@"BezWrite.Loader.Greeting";
NSString* const BWThemeKey=@"BezWrite.Loader.Theme";
NSString* const BWOpenGameKey=@"BezWrite.Loader.OpenGame";
NSString* const BWGameURLKey=@"BezWrite.Loader.GameURL";
NSString* const BWSelectedProfileKey=@"BezWrite.Loader.SelectedProfile";
NSString* const BWProfileNamesKey=@"BezWrite.Loader.ProfileNames";
NSURL* BWProfilesDirectory(void){
    NSURL* documents=[NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    return [documents URLByAppendingPathComponent:@"ReadProfiles" isDirectory:YES];
}
NSURL* BWSelectedProfileURL(void){
    NSString* file=[NSUserDefaults.standardUserDefaults stringForKey:BWSelectedProfileKey];
    if(file.length&&[file isEqualToString:file.lastPathComponent]&&[file.pathExtension.lowercaseString isEqualToString:@"json"])
        return [BWProfilesDirectory() URLByAppendingPathComponent:file];
    return [NSBundle.mainBundle URLForResource:@"recovered-remaster" withExtension:@"json"];
}
BOOL BWValidGameURL(NSString* value){
    if(!value.length||value.length>2048)return NO;
    NSURL* url=[NSURL URLWithString:value];NSString* scheme=url.scheme.lowercaseString;
    if(!scheme.length)return NO;
    return ![@[@"file",@"data",@"javascript",@"tel",@"sms",@"mailto"] containsObject:scheme];
}
