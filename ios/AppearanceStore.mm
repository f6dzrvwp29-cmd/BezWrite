#include "AppearanceStore.hpp"
#include "AppStorage.hpp"
#include <cerrno>
#import "Diagnostics.h"
namespace bezwrite {
namespace {
NSURL* directory(NSURL* supplied){return supplied?:[NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;}
}
Appearance loadAppearance(NSURL* supplied) {
    NSURL* root=directory(supplied);if(!root)return {};
    NSURL* file=[root URLByAppendingPathComponent:@"BezWrite.appearance"];
    NSNumber* length=nil;NSError* error=nil;
    if(![file getResourceValue:&length forKey:NSURLFileSizeKey error:&error])return {};
    if(!length||length.unsignedLongLongValue>1024){BWDiagnosticEvent(@"appearance.invalid",@"Settings exceed the size limit");return {};}
    NSData* bytes=[NSData dataWithContentsOfURL:file options:0 error:&error];
    if(!bytes||!bytes.length){BWDiagnosticEvent(@"appearance.read-failed",error.description?:@"Empty settings");return {};}
    auto parsed=parseAppearance({static_cast<const char*>(bytes.bytes),bytes.length});
    if(!parsed)BWDiagnosticEvent(@"appearance.invalid",@"Invalid settings; using defaults");
    return parsed.value_or(Appearance{});
}
bool saveAppearance(Appearance value,NSURL* supplied,NSError** error) {
    NSURL* root=directory(supplied);std::error_code failure;
    if(!root||!prepareDataDirectory(root.fileSystemRepresentation,failure)) {
        if(error)*error=[NSError errorWithDomain:NSPOSIXErrorDomain code:root?failure.value():EINVAL userInfo:nil];return false;
    }
    auto text=serializeAppearance(value);
    NSData* bytes=[NSData dataWithBytes:text.data() length:text.size()];
    BOOL saved=[bytes writeToURL:[root URLByAppendingPathComponent:@"BezWrite.appearance"] options:NSDataWritingAtomic error:error];
    if(saved)BWDiagnosticEvent(@"appearance.saved",[NSString stringWithUTF8String:text.c_str()]);
    return saved;
}
}
