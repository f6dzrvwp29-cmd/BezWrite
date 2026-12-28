#pragma once
#import <Foundation/Foundation.h>
namespace bezwrite {
// An explicit directory is never replaced with an unrelated fallback.
NSURL* writableDataDirectory(NSURL* preferred=nil,NSError** error=nullptr);
}
