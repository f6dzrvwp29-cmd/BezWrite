#import "MetalRenderer.h"
#import "Diagnostics.h"
#include "BezGUI.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>

@implementation BWMetalRenderer {
    id<MTLDevice> _device;
    id<MTLRenderPipelineState> _pipeline;
    id<MTLSamplerState> _sampler;
    id<MTLTexture> _atlas;
}
- (instancetype)initWithDevice:(id<MTLDevice>)device error:(NSError**)error {
    self=[super init];if(!self)return nil;_device=device;
    NSString* source=@"#include <metal_stdlib>\n"
        "using namespace metal;\n"
        "struct Input {float2 p [[attribute(0)]];float2 uv [[attribute(1)]];float4 color [[attribute(2)]];};\n"
        "struct Output {float4 p [[position]];float2 uv;float4 color;};\n"
        "vertex Output bw_vertex(Input in [[stage_in]],constant float4& display [[buffer(1)]]) {\n"
        "Output o;float2 n=(in.p-display.xy)/display.zw;o.p=float4(n.x*2-1,1-n.y*2,0,1);o.uv=in.uv;o.color=in.color;return o;}\n"
        "fragment float4 bw_fragment(Output in [[stage_in]],texture2d<float> tex [[texture(0)]],sampler s [[sampler(0)]]) {return in.color*tex.sample(s,in.uv);}\n";
    id<MTLLibrary> library=[device newLibraryWithSource:source options:nil error:error];
    BWDiagnosticEvent(@"metal.library",library?@"compiled":((error&&*error)?(*error).description:@"nil without NSError"));if(!library)return nil;
    MTLVertexDescriptor* vertices=[MTLVertexDescriptor vertexDescriptor];
    vertices.attributes[0].format=MTLVertexFormatFloat2;vertices.attributes[0].offset=offsetof(BezGUI::DrawVert,pos);vertices.attributes[0].bufferIndex=0;
    vertices.attributes[1].format=MTLVertexFormatFloat2;vertices.attributes[1].offset=offsetof(BezGUI::DrawVert,uv);vertices.attributes[1].bufferIndex=0;
    vertices.attributes[2].format=MTLVertexFormatUChar4Normalized;vertices.attributes[2].offset=offsetof(BezGUI::DrawVert,col);vertices.attributes[2].bufferIndex=0;
    vertices.layouts[0].stride=sizeof(BezGUI::DrawVert);
    MTLRenderPipelineDescriptor* desc=[MTLRenderPipelineDescriptor new];
    desc.vertexFunction=[library newFunctionWithName:@"bw_vertex"];desc.fragmentFunction=[library newFunctionWithName:@"bw_fragment"];desc.vertexDescriptor=vertices;
    auto color=desc.colorAttachments[0];color.pixelFormat=MTLPixelFormatBGRA8Unorm;color.blendingEnabled=YES;
    color.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;color.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
    color.sourceAlphaBlendFactor=MTLBlendFactorOne;color.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
    _pipeline=[device newRenderPipelineStateWithDescriptor:desc error:error];
    BWDiagnosticEvent(@"metal.pipeline",_pipeline?@"ready":((error&&*error)?(*error).description:@"nil without NSError"));if(!_pipeline)return nil;
    MTLSamplerDescriptor* sampler=[MTLSamplerDescriptor new];sampler.minFilter=MTLSamplerMinMagFilterLinear;sampler.magFilter=MTLSamplerMinMagFilterLinear;
    sampler.sAddressMode=MTLSamplerAddressModeClampToEdge;sampler.tAddressMode=MTLSamplerAddressModeClampToEdge;
    _sampler=[device newSamplerStateWithDescriptor:sampler];if(!_sampler){BWDiagnosticEvent(@"metal.sampler",@"newSamplerStateWithDescriptor returned nil");return nil;}
    unsigned char* pixels=nullptr;int width=0,height=0;
    BezGUI::GetIO().Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    auto texture=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:width height:height mipmapped:NO];
    texture.usage=MTLTextureUsageShaderRead;texture.storageMode=MTLStorageModeShared;_atlas=[device newTextureWithDescriptor:texture];if(!_atlas){BWDiagnosticEvent(@"metal.atlas",@"newTextureWithDescriptor returned nil");return nil;}
    [_atlas replaceRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0 withBytes:pixels bytesPerRow:width*4];
    BezGUI::GetIO().Fonts->SetTexID((BezGUI::TextureID)(uintptr_t)(__bridge void*)_atlas);
    BezGUI::GetIO().BackendFlags|=BezGUI::BackendRendererHasVtxOffset;
    return self;
}
- (void)draw:(BezGUI::DrawData*)data encoder:(id<MTLRenderCommandEncoder>)encoder {
    if(!data||data->DisplaySize.x<=0||data->DisplaySize.y<=0)return;
    const float fbw=data->DisplaySize.x*data->FramebufferScale.x,fbh=data->DisplaySize.y*data->FramebufferScale.y;
    if(fbw<=0||fbh<=0)return;
    [encoder setRenderPipelineState:_pipeline];[encoder setCullMode:MTLCullModeNone];
    MTLViewport viewport={0,0,double(fbw),double(fbh),0,1};[encoder setViewport:viewport];
    [encoder setFragmentSamplerState:_sampler atIndex:0];
    const float display[4]={data->DisplayPos.x,data->DisplayPos.y,data->DisplaySize.x,data->DisplaySize.y};
    [encoder setVertexBytes:display length:sizeof(display) atIndex:1];
    for(int i=0;i<data->CmdListsCount;++i) {
        const auto* list=data->CmdLists[i];if(list->VtxBuffer.empty()||list->IdxBuffer.empty())continue;
        auto vertex=[_device newBufferWithBytes:list->VtxBuffer.Data length:list->VtxBuffer.Size*sizeof(BezGUI::DrawVert) options:MTLResourceStorageModeShared];
        auto index=[_device newBufferWithBytes:list->IdxBuffer.Data length:list->IdxBuffer.Size*sizeof(BezGUI::DrawIdx) options:MTLResourceStorageModeShared];
        if(!vertex||!index)continue;
        for(const auto& command:list->CmdBuffer) {
            if(command.UserCallback) {
                // No custom callbacks are emitted by BezWrite's renderer or menu.
                if(command.UserCallback!=BezGUI::ResetRenderStateCallback)command.UserCallback(list,&command);
                [encoder setRenderPipelineState:_pipeline];[encoder setFragmentSamplerState:_sampler atIndex:0];
                [encoder setVertexBytes:display length:sizeof(display) atIndex:1];continue;
            }
            float x0=(command.ClipRect.x-data->DisplayPos.x)*data->FramebufferScale.x;
            float y0=(command.ClipRect.y-data->DisplayPos.y)*data->FramebufferScale.y;
            float x1=(command.ClipRect.z-data->DisplayPos.x)*data->FramebufferScale.x;
            float y1=(command.ClipRect.w-data->DisplayPos.y)*data->FramebufferScale.y;
            x0=std::max(0.f,x0);y0=std::max(0.f,y0);x1=std::min(fbw,x1);y1=std::min(fbh,y1);
            if(x1<=x0||y1<=y0)continue;
            MTLScissorRect scissor={NSUInteger(x0),NSUInteger(y0),NSUInteger(x1)-NSUInteger(x0),NSUInteger(y1)-NSUInteger(y0)};if(!scissor.width||!scissor.height)continue;[encoder setScissorRect:scissor];
            id<MTLTexture> texture=(__bridge id<MTLTexture>)(void*)(uintptr_t)command.GetTexID();
            [encoder setFragmentTexture:texture?:_atlas atIndex:0];
            [encoder setVertexBuffer:vertex offset:command.VtxOffset*sizeof(BezGUI::DrawVert) atIndex:0];
            MTLIndexType type=sizeof(BezGUI::DrawIdx)==2?MTLIndexTypeUInt16:MTLIndexTypeUInt32;
            [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:command.ElemCount indexType:type indexBuffer:index indexBufferOffset:command.IdxOffset*sizeof(BezGUI::DrawIdx)];
        }
    }
}
@end

