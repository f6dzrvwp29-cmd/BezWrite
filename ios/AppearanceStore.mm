#include "AppearanceStore.hpp"
#include "StoragePaths.hpp"
#import "Diagnostics.h"
#include <cstdlib>
namespace bezwrite {
namespace {
NSString* const preferenceKey=@"BezWrite.Appearance.v2";
std::optional<Appearance> decode(NSString* text) {
    if(!text)return std::nullopt;
    NSData* bytes=[text dataUsingEncoding:NSUTF8StringEncoding];
    if(!bytes||!bytes.length)return std::nullopt;
    return parseAppearance({static_cast<const char*>(bytes.bytes),bytes.length});
}
std::optional<Appearance> readFile(NSURL* root) {
    if(!root)return std::nullopt;
    NSURL* file=[root URLByAppendingPathComponent:@"BezWrite.appearance"];
    NSNumber* length=nil;if(![file getResourceValue:&length forKey:NSURLFileSizeKey error:nil]||length.unsignedLongLongValue>1024)return std::nullopt;
    NSError* error=nil;NSString* text=[NSString stringWithContentsOfURL:file encoding:NSUTF8StringEncoding error:&error];
    auto parsed=decode(text);if(!parsed&&text)BWDiagnosticEvent(@"appearance.invalid",@"Invalid settings; using defaults");return parsed;
}
}
Appearance loadAppearance(NSURL* supplied) {
    if(supplied) {
        if(const char* inherited=std::getenv("BEZWRITE_APPEARANCE")) {
            auto value=parseAppearance(inherited);if(value)return *value;
        }
        return readFile(supplied).value_or(Appearance{});
    }
    if(auto saved=decode([NSUserDefaults.standardUserDefaults stringForKey:preferenceKey]))return *saved;
    NSURL* documents=[NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    if(auto legacy=readFile(documents))return *legacy;
    return readFile(writableDataDirectory()).value_or(Appearance{});
}
bool saveAppearance(Appearance value,NSURL* supplied,NSError** error) {
    const auto bytes=serializeAppearance(value);
    NSString* text=[[NSString alloc]initWithBytes:bytes.data() length:bytes.size() encoding:NSUTF8StringEncoding];
    BOOL preferencesSaved=NO;
    if(!supplied) {
        NSUserDefaults* preferences=NSUserDefaults.standardUserDefaults;
        [preferences setObject:text forKey:preferenceKey];preferencesSaved=[preferences synchronize];
    }
    NSError* fileError=nil;NSURL* root=writableDataDirectory(supplied,&fileError);
    BOOL fileSaved=root&&[text writeToURL:[root URLByAppendingPathComponent:@"BezWrite.appearance"] atomically:YES encoding:NSUTF8StringEncoding error:&fileError];
    if(preferencesSaved||fileSaved){if(error)*error=nil;BWDiagnosticEvent(@"appearance.saved",text);return true;}
    BWDiagnosticEvent(@"appearance.save-failed",fileError.description?:@"Preferences could not be flushed");
    if(error)*error=fileError?:[NSError errorWithDomain:NSCocoaErrorDomain code:NSFileWriteNoPermissionError userInfo:nil];return false;
}
}
