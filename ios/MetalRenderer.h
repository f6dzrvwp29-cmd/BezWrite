#import <MetalKit/MetalKit.h>
#include "BezGUI.hpp"
NS_ASSUME_NONNULL_BEGIN
@interface BWMetalRenderer:NSObject
- (nullable instancetype)initWithDevice:(id<MTLDevice>)device error:(NSError* _Nullable* _Nullable)error;
- (void)draw:(BezGUI::DrawData*)data encoder:(id<MTLRenderCommandEncoder>)encoder;
@end
NS_ASSUME_NONNULL_END
