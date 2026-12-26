#import <MetalKit/MetalKit.h>
struct ImDrawData;
@interface BWMetalRenderer:NSObject
- (nullable instancetype)initWithDevice:(id<MTLDevice>)device error:(NSError**)error;
- (void)draw:(ImDrawData*)data encoder:(id<MTLRenderCommandEncoder>)encoder;
@end
