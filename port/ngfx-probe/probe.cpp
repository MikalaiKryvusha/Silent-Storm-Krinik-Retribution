// Bind one staged NGfx solid quad to an EmdawnWebGPU render target and read back its pixels.
// [TESTED: 2026-12-06 · Emdawn register readback and controls at DPR 1 and 2 · testcases/reports/2026-12-06_ngfx_wasm.md]
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string_view>

#include <emscripten/html5.h>
#include <webgpu/webgpu_cpp.h>

#include "ngfx-contract.h"

namespace {

constexpr std::uint32_t kExtent = 64;
constexpr std::uint32_t kBytesPerPixel = 4;
constexpr std::uint32_t kBytesPerRow = kExtent * kBytesPerPixel;
constexpr std::uint32_t kReadbackSize = kExtent * kBytesPerRow;
constexpr std::size_t kReserved = 512;
constexpr int kRegister = 1;
constexpr int kAbsentRegister = 2;
constexpr auto kFormat = wgpu::TextureFormat::BGRA8Unorm;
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
constexpr CVec4 kDiffuse = {102.0F / 256, 153.0F / 256, 85.0F / 256, 1};

enum class Mode { Draw, OmitDraw, OmitIndex, MissingRegister, UnexpectedValidation };

struct Probe {
    Mode mode = Mode::Draw;
    int registerId = -1;
    bool registered = false;
    bool badQuad = false;
    bool uncapturedError = false;
    unsigned draws = 0;
    CTRect<float> rect{};
    std::uint32_t packed = 0;
    std::array<Vertex, 4> vertices{};
    std::array<std::uint32_t, 6> indices{};
    wgpu::Device device;
    wgpu::Texture texture;
    wgpu::CommandEncoder encoder;
    wgpu::Buffer readback;
};

Probe probe;
wgpu::Instance instance = wgpuCreateInstance(nullptr);

constexpr char kShader[] = R"wgsl(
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

void complete(int code)
{
    std::printf("kr-probe-exit=%d\n", probe.uncapturedError ? 4 : code);
}

void reportError(const char* stage, int code, wgpu::StringView message)
{
    std::fprintf(stderr, "%s: %.*s\n", stage, static_cast<int>(message.length), message.data);
    complete(code);
}

wgpu::RenderPipeline makePipeline()
{
    wgpu::ShaderSourceWGSL source{};
    source.code = kShader;
    wgpu::ShaderModuleDescriptor shaderDesc{};
    shaderDesc.nextInChain = &source;
    const auto shader = probe.device.CreateShaderModule(&shaderDesc);

    const wgpu::VertexAttribute attributes[] = {
        {.format = wgpu::VertexFormat::Float32x3},
        {.format = wgpu::VertexFormat::Unorm8x4BGRA, .offset = offsetof(Vertex, diffuse), .shaderLocation = 1},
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
    target.blend = &blend;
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
    return probe.device.CreateRenderPipeline(&descriptor);
}

wgpu::RenderPassEncoder beginPass(wgpu::LoadOp load)
{
    wgpu::RenderPassColorAttachment attachment{};
    attachment.view = probe.texture.CreateView();
    attachment.loadOp = load;
    attachment.storeOp = wgpu::StoreOp::Store;
    attachment.clearValue = {kClear[0] / 255.0, kClear[1] / 255.0, kClear[2] / 255.0, kClear[3] / 255.0};
    wgpu::RenderPassDescriptor descriptor{};
    descriptor.colorAttachmentCount = 1;
    descriptor.colorAttachments = &attachment;
    return probe.encoder.BeginRenderPass(&descriptor);
}

void drawQuad()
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

    const auto pass = beginPass(wgpu::LoadOp::Load);
    pass.SetPipeline(makePipeline());
    pass.SetVertexBuffer(0, vertexBuffer);
    if (probe.mode != Mode::OmitIndex) pass.SetIndexBuffer(indexBuffer, wgpu::IndexFormat::Uint32);
    pass.DrawIndexed(probe.indices.size());
    probe.draws++;
    pass.End();
}

Color loadPixel(const std::uint8_t* bytes, unsigned x, unsigned y)
{
    const auto* bgra = bytes + y * kBytesPerRow + x * kBytesPerPixel;
    return {bgra[2], bgra[1], bgra[0], bgra[3]};
}

void onMap(wgpu::MapAsyncStatus status, wgpu::StringView message)
{
    if (status != wgpu::MapAsyncStatus::Success) {
        reportError("WebGPU readback", 4, message);
        return;
    }
    const auto* bytes = static_cast<const std::uint8_t*>(probe.readback.GetConstMappedRange());
    const Color color = loadPixel(bytes, 28, 28);
    unsigned samples = 0;
    unsigned mismatches = 0;
    for (unsigned y = 28; y < 36; y++) {
        for (unsigned x = 28; x < 36; x++) {
            samples++;
            if (loadPixel(bytes, x, y) != color) mismatches++;
        }
    }
    probe.readback.Unmap();

    std::printf("{\"dpr\":%.12g,\"register\":%d,\"rect\":[%g,%g,%g,%g],\"packed\":\"%08x\","
        "\"geometry\":{\"reserved\":%zu,\"vertices\":%zu,\"vertexBytes\":%zu,\"indices\":%zu,\"indexBytes\":%zu,\"draws\":%u},"
        "\"indexOrder\":[%u,%u,%u,%u,%u,%u],"
        "\"rgba\":[%u,%u,%u,%u],\"samples\":%u,\"mismatches\":%u}\n",
        emscripten_get_device_pixel_ratio(), probe.registerId, probe.rect.x1, probe.rect.y1, probe.rect.x2, probe.rect.y2,
        static_cast<unsigned>(probe.packed), kReserved, probe.vertices.size(), sizeof(probe.vertices), probe.indices.size(),
        sizeof(probe.indices), probe.draws, probe.indices[0], probe.indices[1], probe.indices[2],
        probe.indices[3], probe.indices[4], probe.indices[5], color[0], color[1], color[2], color[3], samples, mismatches);
    complete(0);
}

void onValidation(wgpu::PopErrorScopeStatus status, wgpu::ErrorType type, wgpu::StringView message)
{
    if (status != wgpu::PopErrorScopeStatus::Success || type != wgpu::ErrorType::NoError) {
        reportError("WebGPU validation", 3, message);
    } else if (!probe.registered) {
        std::fprintf(stderr, "register %d unavailable\n", probe.registerId);
        complete(2);
    } else if (probe.badQuad) {
        std::fputs("unsupported quad contract\n", stderr);
        complete(1);
    } else {
        probe.readback.MapAsync(wgpu::MapMode::Read, 0, kReadbackSize, kCallback, onMap);
    }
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
    probe.texture = device.CreateTexture(&texture);
    probe.encoder = device.CreateCommandEncoder();
    beginPass(wgpu::LoadOp::Clear).End();

    NGfx::CRenderContext context;
    NGfx::ModulateRegister(&context, probe.mode == Mode::MissingRegister ? kAbsentRegister : kRegister, kDiffuse);

    wgpu::BufferDescriptor readback{};
    readback.size = kReadbackSize;
    readback.usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead;
    probe.readback = device.CreateBuffer(&readback);
    wgpu::TexelCopyTextureInfo from{};
    from.texture = probe.texture;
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

std::uint32_t GetDWORDColor(const CVec4& color)
{
    // Match the source packer's 256 scale and round-to-nearest-even before clamping.
    const auto channel = [](float value) { return static_cast<std::uint32_t>(std::clamp(std::nearbyint(value * 256), 0.0F, 255.0F)); };
    return (channel(color.w) << 24) | (channel(color.x) << 16) | (channel(color.y) << 8) | channel(color.z);
}

C2DQuadsRenderer::C2DQuadsRenderer(const CRenderContext& context, const CVec2& screen, int mode)
    : context_(context), screen_(screen), mode_(mode) {}

void C2DQuadsRenderer::AddRect(const CTRect<float>& rect, const void* texture, const CTRect<float>&, SPixel8888 color)
{
    probe.registerId = context_.registerId;
    probe.registered = context_.registerId == kRegister;
    probe.badQuad = mode_ != QRM_SOLID || context_.blend != COMBINE_MUL || texture || pending_;
    pending_ = probe.registered && !probe.badQuad;
    rect_ = rect;
    color_ = color;
}

C2DQuadsRenderer::~C2DQuadsRenderer()
{
    if (!pending_) return;
    probe.rect = rect_;
    probe.packed = color_.color;
    const auto vertex = [this](float x, float y) {
        // WebGPU rasterizes integer pixel edges without the old Direct3D half-pixel bias.
        return Vertex{2 * x / screen_.x - 1, 1 - 2 * y / screen_.y, 0, 0, 0, 0, 0, color_.color, 0};
    };
    probe.vertices = {vertex(rect_.x1, rect_.y1), vertex(rect_.x1, rect_.y2),
                      vertex(rect_.x2, rect_.y2), vertex(rect_.x2, rect_.y1)};

    STriangleList list;
    MakeQuadTriList(1, &list);
    if (list.count != 2 || list.base != 0) {
        probe.badQuad = true;
        return;
    }
    for (int i = 0; i < list.count; i++) {
        const auto& triangle = list.triangles[i];
        probe.indices[i * 3] = triangle.a;
        probe.indices[i * 3 + 1] = triangle.b;
        probe.indices[i * 3 + 2] = triangle.c;
    }
    if (probe.mode != Mode::OmitDraw) drawQuad();
}

} // namespace NGfx

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    const std::string_view mode = argv[1];
    if (mode == "omit-draw") probe.mode = Mode::OmitDraw;
    else if (mode == "omit-index") probe.mode = Mode::OmitIndex;
    else if (mode == "missing-register") probe.mode = Mode::MissingRegister;
    else if (mode == "unexpected-validation") probe.mode = Mode::UnexpectedValidation;
    else if (mode != "draw") return 1;

    instance.RequestAdapter(nullptr, kCallback, onAdapter);
}
