#include "grid_renderer.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace {

constexpr int kColumns = 8;
constexpr int kRows = 6;
constexpr std::size_t kVerticesPerCell = 6;
constexpr std::size_t kVertexCount = (kColumns * kRows + 1) * kVerticesPerCell;
constexpr float kBoardFraction = 0.75F;
constexpr float kUnitMarkerHalfWidth = 0.24F;
const kr::TacticalGrid kGrid(kColumns, kRows);

using Color = std::array<float, 3>;
constexpr Color kLightCell{0.20F, 0.30F, 0.33F};
constexpr Color kDarkCell{0.13F, 0.21F, 0.24F};
constexpr Color kSelectedCell{0.32F, 0.75F, 0.58F};
constexpr Color kReachableCell{0.27F, 0.48F, 0.54F};
constexpr Color kUnitMarker{0.95F, 0.76F, 0.39F};

struct Layout {
  float left;
  float top;
  float cellSize;
};

struct Vertex {
  float x;
  float y;
  Color color;
};

// Both drawing and picking use this rectangle before conversion to GPU clip space.
Layout layoutFor(int width, int height) {
  const float cellSize = kBoardFraction * std::min(static_cast<float>(width) / kColumns,
                                                   static_cast<float>(height) / kRows);
  return {(width - cellSize * kColumns) / 2.0F, (height - cellSize * kRows) / 2.0F, cellSize};
}

constexpr char kShader[] = R"wgsl(
struct VertexOutput {
  @builtin(position) position: vec4f,
  @location(0) color: vec3f,
}

@vertex fn vertexMain(@location(0) position: vec2f, @location(1) color: vec3f) -> VertexOutput {
  return VertexOutput(vec4f(position, 0.0, 1.0), color);
}

@fragment fn fragmentMain(input: VertexOutput) -> @location(0) vec4f {
  return vec4f(input.color, 1.0);
}
)wgsl";

}  // namespace

void GridRenderer::initialize(const wgpu::Device& device, wgpu::TextureFormat format) {
  wgpu::ShaderSourceWGSL source{};
  source.code = kShader;
  wgpu::ShaderModuleDescriptor shaderDescriptor{};
  shaderDescriptor.nextInChain = &source;
  const auto shader = device.CreateShaderModule(&shaderDescriptor);

  wgpu::VertexAttribute attributes[2]{};
  attributes[0].format = wgpu::VertexFormat::Float32x2;
  attributes[1].format = wgpu::VertexFormat::Float32x3;
  attributes[1].offset = offsetof(Vertex, color);
  attributes[1].shaderLocation = 1;

  wgpu::VertexBufferLayout layout{};
  layout.stepMode = wgpu::VertexStepMode::Vertex;
  layout.arrayStride = sizeof(Vertex);
  layout.attributeCount = 2;
  layout.attributes = attributes;

  wgpu::ColorTargetState target{};
  target.format = format;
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
  pipeline_ = device.CreateRenderPipeline(&descriptor);

  wgpu::BufferDescriptor buffer{};
  buffer.size = kVertexCount * sizeof(Vertex);
  buffer.usage = wgpu::BufferUsage::Vertex | wgpu::BufferUsage::CopyDst;
  vertices_ = device.CreateBuffer(&buffer);
}

std::optional<kr::GridCell> GridRenderer::hitTest(int width, int height, int x, int y) const {
  if (width <= 0 || height <= 0) return std::nullopt;
  const auto layout = layoutFor(width, height);
  const float localX = x - layout.left;
  const float localY = y - layout.top;
  if (localX < 0 || localX >= layout.cellSize * kColumns || localY < 0 || localY >= layout.cellSize * kRows) {
    return std::nullopt;
  }
  const kr::GridCell cell{static_cast<int>(localX / layout.cellSize), static_cast<int>(localY / layout.cellSize)};
  if (!kGrid.contains(cell)) return std::nullopt;
  return cell;
}

const kr::TacticalGrid& GridRenderer::map() const { return kGrid; }

void GridRenderer::draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, int width, int height,
                        std::optional<kr::GridCell> selected, const kr::TacticalUnit& unit) const {
  if (width <= 0 || height <= 0) return;
  const auto layout = layoutFor(width, height);
  const float scaleX = 2.0F / width;
  const float scaleY = 2.0F / height;
  std::array<Vertex, kVertexCount> data{};
  auto output = data.begin();
  const auto addQuad = [&](float left, float top, float right, float bottom, const Color& color) {
    const Vertex topLeft{left * scaleX - 1.0F, 1.0F - top * scaleY, color};
    const Vertex topRight{right * scaleX - 1.0F, 1.0F - top * scaleY, color};
    const Vertex bottomLeft{left * scaleX - 1.0F, 1.0F - bottom * scaleY, color};
    const Vertex bottomRight{right * scaleX - 1.0F, 1.0F - bottom * scaleY, color};
    *output++ = topLeft;
    *output++ = bottomLeft;
    *output++ = topRight;
    *output++ = topRight;
    *output++ = bottomLeft;
    *output++ = bottomRight;
  };
  for (int row = 0; row < kRows; ++row) {
    const float top = layout.top + row * layout.cellSize;
    const float bottom = layout.top + (row + 1) * layout.cellSize;
    for (int column = 0; column < kColumns; ++column) {
      const float left = layout.left + column * layout.cellSize;
      const float right = layout.left + (column + 1) * layout.cellSize;
      const kr::GridCell cell{column, row};
      const Color* color = (row + column) % 2 == 0 ? &kLightCell : &kDarkCell;
      if (selected == cell) {
        color = &kSelectedCell;
      } else if (kr::canStep(kGrid, unit, cell)) {
        color = &kReachableCell;
      }
      addQuad(left, top, right, bottom, *color);
    }
  }
  if (kGrid.contains(unit.cell)) {
    const float x = layout.left + (unit.cell.column + 0.5F) * layout.cellSize;
    const float y = layout.top + (unit.cell.row + 0.5F) * layout.cellSize;
    const float halfWidth = kUnitMarkerHalfWidth * layout.cellSize;
    addQuad(x - halfWidth, y - halfWidth, x + halfWidth, y + halfWidth, kUnitMarker);
  }

  const auto vertexCount = static_cast<uint32_t>(output - data.begin());
  queue.WriteBuffer(vertices_, 0, data.data(), vertexCount * sizeof(Vertex));
  pass.SetPipeline(pipeline_);
  pass.SetVertexBuffer(0, vertices_);
  pass.Draw(vertexCount);
}
