#include "StoragePaths.hpp"
namespace bezwrite {
NSURL* writableDataDirectory(NSURL* preferred,NSError** error) {
    NSFileManager* manager=NSFileManager.defaultManager;
    NSMutableArray<NSURL*>* candidates=[NSMutableArray new];
    if(preferred)[candidates addObject:preferred];
    else {
        for(NSNumber* kind in @[@(NSDocumentDirectory),@(NSApplicationSupportDirectory),@(NSCachesDirectory)]) {
            NSURL* base=[manager URLsForDirectory:NSSearchPathDirectory(kind.unsignedIntegerValue) inDomains:NSUserDomainMask].firstObject;
            if(base)[candidates addObject:kind.unsignedIntegerValue==NSDocumentDirectory?base:[base URLByAppendingPathComponent:@"BezWrite" isDirectory:YES]];
        }
        NSString* temporary=NSTemporaryDirectory();if(temporary.length)[candidates addObject:[[NSURL fileURLWithPath:temporary isDirectory:YES] URLByAppendingPathComponent:@"BezWrite" isDirectory:YES]];
    }
    NSError* last=nil;
    for(NSURL* directory in candidates) {
        if(![manager createDirectoryAtURL:directory withIntermediateDirectories:YES attributes:nil error:&last])continue;
        NSURL* probe=[directory URLByAppendingPathComponent:[@".bezwrite-probe-" stringByAppendingString:NSUUID.UUID.UUIDString]];
        if(![[NSData dataWithBytes:"1" length:1] writeToURL:probe options:NSDataWritingWithoutOverwriting error:&last])continue;
        [manager removeItemAtURL:probe error:nil];if(error)*error=nil;return directory;
    }
    if(error)*error=last?:[NSError errorWithDomain:NSCocoaErrorDomain code:NSFileWriteNoPermissionError userInfo:@{NSLocalizedDescriptionKey:@"Нет доступного каталога данных приложения"}];
    return nil;
}
}
