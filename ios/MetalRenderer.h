#import <MetalKit/MetalKit.h>
struct ImDrawData;
NS_ASSUME_NONNULL_BEGIN
@interface BWMetalRenderer:NSObject
- (nullable instancetype)initWithDevice:(id<MTLDevice>)device error:(NSError* _Nullable* _Nullable)error;
- (void)draw:(ImDrawData*)data encoder:(id<MTLRenderCommandEncoder>)encoder;
@end
NS_ASSUME_NONNULL_END
