#pragma once
#include "ReadOnly.hpp"
#import <Foundation/Foundation.h>
namespace bezwrite {
std::optional<Profile> loadProfile(NSData*,std::string& reason);
}
