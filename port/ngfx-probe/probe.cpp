// Render the staged NGfx register operations through EmdawnWebGPU and read back their pixels.
// [TESTED: 2026-12-06 · register draws and depth/stencil/color state readback at DPR 1 and 2 · testcases/reports/2026-12-06_ngfx_render_states.md]
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string_view>

#include <emscripten/html5.h>
#include <webgpu/webgpu_cpp.h>

#include "ngfx-contract.h"
#include "webgpu_capability.h"

namespace NGfx {
struct CTexture {
    int registerId;
    wgpu::Texture handle;
};
}

namespace {

constexpr std::uint32_t kExtent = 64;
constexpr std::uint32_t kBytesPerPixel = 4;
constexpr std::uint32_t kBytesPerRow = kExtent * kBytesPerPixel;
constexpr std::uint32_t kReadbackSize = kExtent * kBytesPerRow;
constexpr std::size_t kReserved = 512;
constexpr int kRegister = 1;
constexpr int kCopyDestination = 2;
constexpr int kAbsentSource = 3;
constexpr auto kFormat = wgpu::TextureFormat::BGRA8Unorm;
constexpr auto kDepthStencilFormat = wgpu::TextureFormat::Depth24PlusStencil8;
constexpr auto kCallback = wgpu::CallbackMode::AllowSpontaneous;

// The probe preserves the selected input layout while writing its own positions for WebGPU.
struct Vertex {
    float x, y, z;
    std::uint32_t normal;
    float u, v;
    std::uint32_t lightmap;
    std::uint32_t diffuse;
    std::uint32_t secondary;
};
static_assert(sizeof(Vertex) == 36 && offsetof(Vertex, diffuse) == 28);

using Color = std::array<unsigned, 4>;
constexpr Color kClear = {160, 150, 84, 255};
constexpr std::array<Color, 4> kPattern = {{
    {17, 53, 131, 64},
    {201, 37, 5, 128},
    {33, 160, 20, 0},
    {44, 12, 175, 255},
}};
constexpr CVec4 kDiffuse = {102.0F / 256, 153.0F / 256, 85.0F / 256, 1};

enum class Mode { Draw,
                  OmitDraw,
                  OmitIndex,
                  MissingRegister,
                  UnexpectedValidation,
                  Copy,
                  CopyOmitDraw,
                  MissingSource,
                  AliasSource };
enum class StateFixture { None,
                          Depth,
                          Stencil,
                          ColorMask };

struct Probe {
    Mode mode = Mode::Draw;
    StateFixture fixture = StateFixture::None;
    bool stateEnabled = false;
    int registerId = -1;
    int sourceId = -1;
    bool registered = false;
    bool missingSource = false;
    bool aliasSource = false;
    bool badQuad = false;
    bool uncapturedError = false;
    unsigned draws = 0;
    CTRect<float> rect{};
    std::uint32_t packed = 0;
    std::array<Vertex, 4> vertices{};
    std::array<std::uint32_t, 6> indices{};
    wgpu::Device device;
    NGfx::CTexture target{-1, nullptr};
    NGfx::CTexture source{kRegister, nullptr};
    wgpu::Texture depthStencil;
    wgpu::CommandEncoder encoder;
    wgpu::Buffer readback;
};

Probe probe;
wgpu::Instance instance = wgpuCreateInstance(nullptr);

bool copying()
{
    return probe.mode == Mode::Copy || probe.mode == Mode::CopyOmitDraw ||
           probe.mode == Mode::MissingSource || probe.mode == Mode::AliasSource;
}

constexpr char kSolidShader[] = R"wgsl(
struct VertexOutput {
  @builtin(position) position: vec4f,
  @location(0) diffuse: vec4f,
}
@vertex fn vertexMain(@location(0) position: vec3f, @location(1) diffuse: vec4f) -> VertexOutput {
  return VertexOutput(vec4f(position, 1.0), diffuse);
}
@fragment fn fragmentMain(input: VertexOutput) -> @location(0) vec4f {
  return input.diffuse;
}
)wgsl";

constexpr char kCopyShader[] = R"wgsl(
struct VertexOutput {
  @builtin(position) position: vec4f,
  @location(0) uv: vec2f,
}
@group(0) @binding(0) var sourceTexture: texture_2d<f32>;
@group(0) @binding(1) var sourceSampler: sampler;
@vertex fn vertexMain(@location(0) position: vec3f, @location(1) uv: vec2f) -> VertexOutput {
  return VertexOutput(vec4f(position, 1.0), uv);
}
@fragment fn fragmentMain(input: VertexOutput) -> @location(0) vec4f {
  return textureSample(sourceTexture, sourceSampler, input.uv);
}
)wgsl";

void complete(int code)
{
    std::printf("kr-probe-exit=%d\n", probe.uncapturedError ? 4 : code);
}

void reportError(const char* stage, int code, wgpu::StringView message)
{
    std::fprintf(stderr, "%s: %.*s\n", stage, static_cast<int>(message.length), message.data);
    complete(code);
}

struct PipelineState {
    const NGfx::CTexture* source = nullptr;
    bool multiply = false;
    wgpu::ColorWriteMask writeMask = wgpu::ColorWriteMask::All;
    const wgpu::DepthStencilState* depthStencil = nullptr;
};

wgpu::RenderPipeline makePipeline(const PipelineState& state)
{
    const bool textured = state.source != nullptr;
    wgpu::ShaderSourceWGSL source{};
    source.code = textured ? kCopyShader : kSolidShader;
    wgpu::ShaderModuleDescriptor shaderDesc{};
    shaderDesc.nextInChain = &source;
    const auto shader = probe.device.CreateShaderModule(&shaderDesc);

    const wgpu::VertexAttribute attributes[] = {
        {.format = wgpu::VertexFormat::Float32x3},
        {.format = textured ? wgpu::VertexFormat::Float32x2 : wgpu::VertexFormat::Unorm8x4BGRA,
         .offset = textured ? offsetof(Vertex, u) : offsetof(Vertex, diffuse),
         .shaderLocation = 1},
    };
    wgpu::VertexBufferLayout layout{};
    layout.arrayStride = sizeof(Vertex);
    layout.attributeCount = std::size(attributes);
    layout.attributes = attributes;

    wgpu::BlendState blend{};
    blend.color = {wgpu::BlendOperation::Add, wgpu::BlendFactor::Zero, wgpu::BlendFactor::Src};
    blend.alpha = {wgpu::BlendOperation::Add, wgpu::BlendFactor::Zero, wgpu::BlendFactor::SrcAlpha};
    wgpu::ColorTargetState target{};
    target.format = kFormat;
    target.writeMask = state.writeMask;
    if (state.multiply) target.blend = &blend;
    wgpu::FragmentState fragment{};
    fragment.module = shader;
    fragment.entryPoint = "fragmentMain";
    fragment.targetCount = 1;
    fragment.targets = &target;

    wgpu::RenderPipelineDescriptor descriptor{};
    descriptor.vertex.module = shader;
    descriptor.vertex.entryPoint = "vertexMain";
    descriptor.vertex.bufferCount = 1;
    descriptor.vertex.buffers = &layout;
    descriptor.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
    descriptor.fragment = &fragment;
    descriptor.depthStencil = state.depthStencil;
    return probe.device.CreateRenderPipeline(&descriptor);
}

wgpu::RenderPassEncoder beginPass(wgpu::LoadOp load, const wgpu::RenderPassDepthStencilAttachment* depthStencil = nullptr)
{
    wgpu::RenderPassColorAttachment attachment{};
    attachment.view = probe.target.handle.CreateView();
    attachment.loadOp = load;
    attachment.storeOp = wgpu::StoreOp::Store;
    attachment.clearValue = {kClear[0] / 255.0, kClear[1] / 255.0, kClear[2] / 255.0, kClear[3] / 255.0};
    wgpu::RenderPassDescriptor descriptor{};
    descriptor.colorAttachmentCount = 1;
    descriptor.colorAttachments = &attachment;
    descriptor.depthStencilAttachment = depthStencil;
    return probe.encoder.BeginRenderPass(&descriptor);
}

wgpu::BindGroup bindSource(const wgpu::RenderPipeline& pipeline, const wgpu::Texture& texture)
{
    wgpu::SamplerDescriptor sampling{};
    sampling.addressModeU = wgpu::AddressMode::ClampToEdge;
    sampling.addressModeV = wgpu::AddressMode::ClampToEdge;
    sampling.magFilter = wgpu::FilterMode::Linear;
    sampling.minFilter = wgpu::FilterMode::Linear;
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .textureView = texture.CreateView()},
        {.binding = 1, .sampler = probe.device.CreateSampler(&sampling)},
    };
    wgpu::BindGroupDescriptor descriptor{};
    descriptor.layout = pipeline.GetBindGroupLayout(0);
    descriptor.entryCount = std::size(entries);
    descriptor.entries = entries;
    return probe.device.CreateBindGroup(&descriptor);
}

void drawQuad(const PipelineState& state, const wgpu::RenderPassDepthStencilAttachment* attachment = nullptr,
              std::uint32_t stencilReference = 0)
{
    wgpu::BufferDescriptor vertices{};
    vertices.size = kReserved * sizeof(Vertex);
    vertices.usage = wgpu::BufferUsage::Vertex | wgpu::BufferUsage::CopyDst;
    const auto vertexBuffer = probe.device.CreateBuffer(&vertices);
    wgpu::BufferDescriptor indices{};
    indices.size = sizeof(probe.indices);
    indices.usage = wgpu::BufferUsage::Index | wgpu::BufferUsage::CopyDst;
    const auto indexBuffer = probe.device.CreateBuffer(&indices);
    const auto queue = probe.device.GetQueue();
    queue.WriteBuffer(vertexBuffer, 0, probe.vertices.data(), sizeof(probe.vertices));
    queue.WriteBuffer(indexBuffer, 0, probe.indices.data(), sizeof(probe.indices));

    const auto pass = beginPass(wgpu::LoadOp::Load, attachment);
    const auto pipeline = makePipeline(state);
    pass.SetPipeline(pipeline);
    pass.SetVertexBuffer(0, vertexBuffer);
    if (state.source) pass.SetBindGroup(0, bindSource(pipeline, state.source->handle));
    if (stencilReference) pass.SetStencilReference(stencilReference);
    if (probe.mode != Mode::OmitIndex) pass.SetIndexBuffer(indexBuffer, wgpu::IndexFormat::Uint32);
    pass.DrawIndexed(probe.indices.size());
    probe.draws++;
    pass.End();
}

bool assembleQuad(const CTRect<float>& rect, const CVec2& screen, const CTRect<float>& source, std::uint32_t color, float z = 0)
{
    probe.rect = rect;
    probe.packed = color;
    const auto vertex = [&](float x, float y, float u, float v) {
        // WebGPU rasterizes integer pixel edges without the old Direct3D half-pixel bias.
        return Vertex{2 * x / screen.x - 1, 1 - 2 * y / screen.y, z, 0, u / kExtent, v / kExtent, 0, color, 0};
    };
    probe.vertices = {vertex(rect.x1, rect.y1, source.x1, source.y1), vertex(rect.x1, rect.y2, source.x1, source.y2),
                      vertex(rect.x2, rect.y2, source.x2, source.y2), vertex(rect.x2, rect.y1, source.x2, source.y1)};

    NGfx::STriangleList list;
    NGfx::MakeQuadTriList(1, &list);
    if (list.count != 2 || list.base != 0) {
        probe.badQuad = true;
        return false;
    }
    for (int i = 0; i < list.count; i++) {
        const auto& triangle = list.triangles[i];
        probe.indices[i * 3] = triangle.a;
        probe.indices[i * 3 + 1] = triangle.b;
        probe.indices[i * 3 + 2] = triangle.c;
    }
    return true;
}

std::uint32_t packColor(const Color& color)
{
    return (color[3] << 24) | (color[0] << 16) | (color[1] << 8) | color[2];
}

wgpu::RenderPassDepthStencilAttachment prepareDepthStencil()
{
    wgpu::TextureDescriptor texture{};
    texture.size = {kExtent, kExtent, 1};
    texture.format = kDepthStencilFormat;
    texture.usage = wgpu::TextureUsage::RenderAttachment;
    probe.depthStencil = probe.device.CreateTexture(&texture);
    wgpu::RenderPassDepthStencilAttachment attachment{};
    attachment.view = probe.depthStencil.CreateView();
    attachment.depthLoadOp = wgpu::LoadOp::Clear;
    attachment.depthStoreOp = wgpu::StoreOp::Store;
    attachment.depthClearValue = 1;
    attachment.stencilLoadOp = wgpu::LoadOp::Clear;
    attachment.stencilStoreOp = wgpu::StoreOp::Store;
    attachment.stencilClearValue = 0x31;
    beginPass(wgpu::LoadOp::Load, &attachment).End();
    attachment.depthLoadOp = wgpu::LoadOp::Load;
    attachment.stencilLoadOp = wgpu::LoadOp::Load;
    return attachment;
}

wgpu::DepthStencilState depthStencilState(bool depthEnabled)
{
    wgpu::DepthStencilState state{};
    state.format = kDepthStencilFormat;
    state.depthWriteEnabled = depthEnabled ? wgpu::OptionalBool::True : wgpu::OptionalBool::False;
    state.depthCompare = depthEnabled ? wgpu::CompareFunction::LessEqual : wgpu::CompareFunction::Always;
    state.stencilFront.compare = wgpu::CompareFunction::Always;
    state.stencilFront.failOp = wgpu::StencilOperation::Keep;
    state.stencilFront.depthFailOp = wgpu::StencilOperation::Keep;
    state.stencilFront.passOp = wgpu::StencilOperation::Keep;
    state.stencilBack = state.stencilFront;
    return state;
}

void drawStateRect(const CTRect<float>& rect, const Color& color, float depth, const PipelineState& state,
                   const wgpu::RenderPassDepthStencilAttachment* attachment = nullptr, std::uint32_t reference = 0)
{
    if (assembleQuad(rect, CVec2(kExtent, kExtent), rect, packColor(color), depth)) {
        drawQuad(state, attachment, reference);
    }
}

void renderStateFixture()
{
    probe.registered = true;
    probe.registerId = probe.target.registerId;
    constexpr CTRect<float> full{0, 0, kExtent, kExtent};
    constexpr CTRect<float> left{0, 0, kExtent / 2, kExtent};
    constexpr CTRect<float> right{kExtent / 2, 0, kExtent, kExtent};
    constexpr CTRect<float> bottomLeft{0, kExtent / 2, kExtent / 2, kExtent};
    constexpr CTRect<float> bottomRight{kExtent / 2, kExtent / 2, kExtent, kExtent};

    if (probe.fixture == StateFixture::ColorMask) {
        const auto mask = probe.stateEnabled ? wgpu::ColorWriteMask::Red | wgpu::ColorWriteMask::Green | wgpu::ColorWriteMask::Blue
                                             : wgpu::ColorWriteMask::All;
        drawStateRect(full, {71, 29, 203, 96}, 0, {.writeMask = mask});
        return;
    }

    const auto attachment = prepareDepthStencil();
    if (probe.fixture == StateFixture::Depth) {
        const auto depth = depthStencilState(probe.stateEnabled);
        const PipelineState state{.depthStencil = &depth};
        drawStateRect(full, {28, 104, 219, 255}, 0.25F, state, &attachment);
        drawStateRect(full, {205, 97, 30, 255}, 0.75F, state, &attachment);
        drawStateRect(right, {91, 31, 173, 255}, 0.25F, state, &attachment);
        // A later enabled comparison in a separate patch exposes an accidental write while disabled.
        const auto check = depthStencilState(true);
        drawStateRect({0, 0, 8, 8}, {12, 200, 91, 255}, 0.875F, {.depthStencil = &check}, &attachment);
        return;
    }

    // The writer plants bit 0x80 only on the left. Later exact comparisons check both
    // halves for side effects while leaving the first test visible across the top.
    auto writer = depthStencilState(false);
    writer.stencilFront.passOp = wgpu::StencilOperation::Replace;
    writer.stencilBack = writer.stencilFront;
    writer.stencilWriteMask = 0x80;
    drawStateRect(left, kClear, 0, {.writeMask = wgpu::ColorWriteMask::None, .depthStencil = &writer}, &attachment, 0x80);

    auto stencil = depthStencilState(false);
    stencil.stencilFront.compare = probe.stateEnabled ? wgpu::CompareFunction::Equal : wgpu::CompareFunction::Always;
    stencil.stencilBack = stencil.stencilFront;
    stencil.stencilReadMask = 0x80;
    stencil.stencilWriteMask = 0xff;
    drawStateRect(full, {194, 25, 55, 255}, 0, {.depthStencil = &stencil}, &attachment, 0xf0);
    stencil.stencilFront.compare = wgpu::CompareFunction::Equal;
    stencil.stencilBack = stencil.stencilFront;
    stencil.stencilReadMask = 0xff;
    drawStateRect(bottomLeft, {120, 73, 203, 255}, 0, {.depthStencil = &stencil}, &attachment, 0xb1);
    drawStateRect(bottomRight, {73, 190, 103, 255}, 0, {.depthStencil = &stencil}, &attachment, 0x31);
}

Color loadPixel(const std::uint8_t* bytes, unsigned x, unsigned y)
{
    const auto* bgra = bytes + y * kBytesPerRow + x * kBytesPerPixel;
    return {bgra[2], bgra[1], bgra[0], bgra[3]};
}

Color readBlock(const std::uint8_t* bytes, unsigned left, unsigned top, unsigned side, unsigned& mismatches)
{
    const Color first = loadPixel(bytes, left, top);
    for (unsigned y = top; y < top + side; y++) {
        for (unsigned x = left; x < left + side; x++) {
            if (loadPixel(bytes, x, y) != first) mismatches++;
        }
    }
    return first;
}

void printColor(const Color& color)
{
    std::printf("[%u,%u,%u,%u]", color[0], color[1], color[2], color[3]);
}

void onMap(wgpu::MapAsyncStatus status, wgpu::StringView message)
{
    if (status != wgpu::MapAsyncStatus::Success) {
        reportError("WebGPU readback", 4, message);
        return;
    }
    const auto* bytes = static_cast<const std::uint8_t*>(probe.readback.GetConstMappedRange());
    constexpr unsigned kCenter = 28;
    constexpr unsigned kCenterSide = 8;
    constexpr unsigned kBlockSide = 4;
    constexpr unsigned kNearQuadrant = 14;
    constexpr unsigned kFarQuadrant = 46;
    unsigned mismatches = 0;
    std::printf("{\"dpr\":%.12g,\"register\":%d,\"rect\":[%g,%g,%g,%g],\"packed\":\"%08x\","
                "\"geometry\":{\"reserved\":%zu,\"vertices\":%zu,\"vertexBytes\":%zu,\"indices\":%zu,\"indexBytes\":%zu,\"draws\":%u},"
                "\"indexOrder\":[%u,%u,%u,%u,%u,%u],",
                emscripten_get_device_pixel_ratio(), probe.registerId, probe.rect.x1, probe.rect.y1, probe.rect.x2, probe.rect.y2,
                static_cast<unsigned>(probe.packed), kReserved, probe.vertices.size(), sizeof(probe.vertices), probe.indices.size(),
                sizeof(probe.indices), probe.draws, probe.indices[0], probe.indices[1], probe.indices[2],
                probe.indices[3], probe.indices[4], probe.indices[5]);
    unsigned samples = kCenterSide * kCenterSide;
    if (copying() || probe.fixture != StateFixture::None) {
        const std::array quadrants = {
            readBlock(bytes, kNearQuadrant, kNearQuadrant, kBlockSide, mismatches),
            readBlock(bytes, kFarQuadrant, kNearQuadrant, kBlockSide, mismatches),
            readBlock(bytes, kNearQuadrant, kFarQuadrant, kBlockSide, mismatches),
            readBlock(bytes, kFarQuadrant, kFarQuadrant, kBlockSide, mismatches),
        };
        samples = quadrants.size() * kBlockSide * kBlockSide;
        if (copying()) std::printf("\"source\":%d,", probe.sourceId);
        std::fputs("\"quadrants\":[", stdout);
        for (std::size_t i = 0; i < quadrants.size(); i++) {
            if (i != 0) std::putchar(',');
            printColor(quadrants[i]);
        }
        std::putchar(']');
    } else {
        std::fputs("\"rgba\":", stdout);
        printColor(readBlock(bytes, kCenter, kCenter, kCenterSide, mismatches));
    }
    if (probe.fixture == StateFixture::Depth) {
        std::fputs(",\"depthWriteControl\":", stdout);
        printColor(loadPixel(bytes, 4, 4));
    }
    std::printf(",\"samples\":%u,\"mismatches\":%u}\n", samples, mismatches);
    probe.readback.Unmap();
    complete(0);
}

void onValidation(wgpu::PopErrorScopeStatus status, wgpu::ErrorType type, wgpu::StringView message)
{
    if (status != wgpu::PopErrorScopeStatus::Success || type != wgpu::ErrorType::NoError) {
        reportError("WebGPU validation", 3, message);
    } else if (!probe.registered) {
        std::fprintf(stderr, "register %d unavailable\n", probe.registerId);
        complete(2);
    } else if (probe.missingSource) {
        std::fprintf(stderr, "source register %d unavailable\n", probe.sourceId);
        complete(5);
    } else if (probe.aliasSource) {
        std::fprintf(stderr, "source and destination both register %d\n", probe.registerId);
        complete(6);
    } else if (probe.badQuad) {
        std::fputs("unsupported quad contract\n", stderr);
        complete(1);
    } else {
        probe.readback.MapAsync(wgpu::MapMode::Read, 0, kReadbackSize, kCallback, onMap);
    }
}

void uploadSourcePattern()
{
    wgpu::TextureDescriptor descriptor{};
    descriptor.size = {kExtent, kExtent, 1};
    descriptor.format = kFormat;
    descriptor.usage = wgpu::TextureUsage::CopyDst | wgpu::TextureUsage::TextureBinding;
    probe.source.handle = probe.device.CreateTexture(&descriptor);

    std::array<std::uint8_t, kReadbackSize> pixels;
    for (unsigned y = 0; y < kExtent; y++) {
        for (unsigned x = 0; x < kExtent; x++) {
            const auto& color = kPattern[(y / (kExtent / 2)) * 2 + x / (kExtent / 2)];
            auto* bgra = pixels.data() + y * kBytesPerRow + x * kBytesPerPixel;
            bgra[0] = color[2];
            bgra[1] = color[1];
            bgra[2] = color[0];
            bgra[3] = color[3];
        }
    }
    wgpu::TexelCopyTextureInfo destination{};
    destination.texture = probe.source.handle;
    wgpu::TexelCopyBufferLayout layout{};
    layout.bytesPerRow = kBytesPerRow;
    layout.rowsPerImage = kExtent;
    probe.device.GetQueue().WriteTexture(&destination, pixels.data(), pixels.size(), &layout, &descriptor.size);
}

void onDevice(wgpu::RequestDeviceStatus status, wgpu::Device device, wgpu::StringView message)
{
    if (status != wgpu::RequestDeviceStatus::Success) {
        reportError("WebGPU device", 4, message);
        return;
    }
    probe.device = device;
    if (probe.mode == Mode::UnexpectedValidation) {
        // Exercise the uncaptured-error path before opening the normal draw validation scope.
        wgpu::BufferDescriptor invalid{};
        invalid.size = 4;
        device.CreateBuffer(&invalid);
    }
    device.PushErrorScope(wgpu::ErrorFilter::Validation);
    wgpu::TextureDescriptor texture{};
    texture.size = {kExtent, kExtent, 1};
    texture.format = kFormat;
    texture.usage = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::CopySrc;
    probe.target = {copying() ? kCopyDestination : kRegister, device.CreateTexture(&texture)};
    probe.encoder = device.CreateCommandEncoder();
    beginPass(wgpu::LoadOp::Clear).End();

    if (probe.fixture != StateFixture::None) {
        renderStateFixture();
    } else if (copying()) {
        uploadSourcePattern();
        const int source = probe.mode == Mode::AliasSource     ? kCopyDestination
                           : probe.mode == Mode::MissingSource ? kAbsentSource
                                                               : kRegister;
        NGfx::CopyRegister(kCopyDestination, source);
    } else {
        NGfx::CRenderContext context;
        context.SetVirtualRT();
        NGfx::ModulateRegister(&context, probe.mode == Mode::MissingRegister ? kCopyDestination : kRegister, kDiffuse);
    }

    wgpu::BufferDescriptor readback{};
    readback.size = kReadbackSize;
    readback.usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead;
    probe.readback = device.CreateBuffer(&readback);
    wgpu::TexelCopyTextureInfo from{};
    from.texture = probe.target.handle;
    wgpu::TexelCopyBufferInfo to{};
    to.buffer = probe.readback;
    to.layout.bytesPerRow = kBytesPerRow;
    to.layout.rowsPerImage = kExtent;
    const wgpu::Extent3D size{kExtent, kExtent, 1};
    probe.encoder.CopyTextureToBuffer(&from, &to, &size);
    const auto commands = probe.encoder.Finish();
    device.GetQueue().Submit(1, &commands);
    device.PopErrorScope(kCallback, onValidation);
}

void onAdapter(wgpu::RequestAdapterStatus status, wgpu::Adapter adapter, wgpu::StringView message)
{
    if (status != wgpu::RequestAdapterStatus::Success) {
        reportError("WebGPU adapter", 4, message);
        return;
    }
    wgpu::DeviceDescriptor descriptor{};
    descriptor.SetUncapturedErrorCallback([](const wgpu::Device&, wgpu::ErrorType, wgpu::StringView text) {
        probe.uncapturedError = true;
        std::fprintf(stderr, "uncaptured WebGPU error: %.*s\n", static_cast<int>(text.length), text.data);
    });
    adapter.RequestDevice(&descriptor, kCallback, onDevice);
}

} // namespace

namespace NGfx {

void GetRegisterSize(CTRect<float>* rect)
{
    *rect = {0, 0, kExtent, kExtent};
}

CTexture* GetRegisterTexture(int registerId)
{
    probe.sourceId = registerId;
    if (registerId == probe.source.registerId && probe.source.handle) return &probe.source;
    if (registerId == probe.target.registerId) return &probe.target;
    return nullptr;
}

std::uint32_t GetDWORDColor(const CVec4& color)
{
    // Match the source packer's 256 scale and round-to-nearest-even before clamping.
    const auto channel = [](float value) { return static_cast<std::uint32_t>(std::clamp(std::nearbyint(value * 256), 0.0F, 255.0F)); };
    return packColor({channel(color.x), channel(color.y), channel(color.z), channel(color.w)});
}

C2DQuadsRenderer::C2DQuadsRenderer(const CRenderContext& context, const CVec2& screen, int mode)
    : context_(context), screen_(screen), mode_(mode)
{
    if (mode_ == QRM_SOLID) context_.SetDepth(DEPTH_NONE);
}

void C2DQuadsRenderer::AddRect(const CTRect<float>& rect, CTexture* texture, const CTRect<float>& source, SPixel8888 color)
{
    const bool solid = mode_ == QRM_SOLID;
    const bool sampled = mode_ == QRM_NOCOLOR;
    probe.registerId = context_.registerId;
    probe.registered = context_.virtualTarget && context_.registerId == probe.target.registerId;
    probe.missingSource = sampled && !texture;
    probe.aliasSource = sampled && texture == &probe.target;
    const bool supportedBlend = (solid && !texture && context_.blend == COMBINE_MUL) ||
                                (sampled && context_.blend == COMBINE_NONE);
    probe.badQuad = !supportedBlend || effect_ || pending_ || context_.depth != DEPTH_NONE;
    pending_ = probe.registered && !probe.badQuad && !probe.missingSource && !probe.aliasSource;
    rect_ = rect;
    source_ = source;
    color_ = color;
    texture_ = texture;
}

C2DQuadsRenderer::~C2DQuadsRenderer()
{
    if (!pending_) return;
    if (!assembleQuad(rect_, screen_, source_, color_.color)) return;
    if (probe.mode != Mode::OmitDraw && probe.mode != Mode::CopyOmitDraw) {
        drawQuad({.source = texture_, .multiply = texture_ == nullptr});
    }
}

} // namespace NGfx

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    const std::string_view mode = argv[1];
    if (mode == "omit-draw")
        probe.mode = Mode::OmitDraw;
    else if (mode == "omit-index")
        probe.mode = Mode::OmitIndex;
    else if (mode == "missing-register")
        probe.mode = Mode::MissingRegister;
    else if (mode == "unexpected-validation")
        probe.mode = Mode::UnexpectedValidation;
    else if (mode == "copy")
        probe.mode = Mode::Copy;
    else if (mode == "copy-omit-draw")
        probe.mode = Mode::CopyOmitDraw;
    else if (mode == "missing-source")
        probe.mode = Mode::MissingSource;
    else if (mode == "alias-source")
        probe.mode = Mode::AliasSource;
    else if (mode == "depth-normal" || mode == "depth-disabled") {
        probe.fixture = StateFixture::Depth;
        probe.stateEnabled = mode == "depth-normal";
    } else if (mode == "stencil-test" || mode == "stencil-disabled") {
        probe.fixture = StateFixture::Stencil;
        probe.stateEnabled = mode == "stencil-test";
    } else if (mode == "rgb-mask" || mode == "rgba-mask") {
        probe.fixture = StateFixture::ColorMask;
        probe.stateEnabled = mode == "rgb-mask";
    } else if (mode != "draw")
        return 1;

    if (!kr::web::hasWebGPU()) {
        std::fputs("WebGPU API is unavailable\n", stderr);
        return 4;
    }
    instance.RequestAdapter(nullptr, kCallback, onAdapter);
}
