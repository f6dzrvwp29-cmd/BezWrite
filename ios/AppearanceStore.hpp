#pragma once
#import <Foundation/Foundation.h>
#include "Appearance.hpp"
namespace bezwrite {
Appearance loadAppearance(NSURL* dataDirectory=nil);
bool saveAppearance(Appearance value,NSURL* dataDirectory,NSError** error);
}
