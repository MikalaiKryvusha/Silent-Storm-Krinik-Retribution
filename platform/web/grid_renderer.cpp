#include "grid_renderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace {

constexpr int kColumns = 8;
constexpr int kRows = 6;
constexpr std::size_t kVerticesPerCell = 6;
constexpr std::size_t kSceneQuads = 12;
constexpr std::size_t kMaxQuadsPerTile = 3;
constexpr float kBoardFraction = 0.75F;
constexpr float kFloorDepth = -0.22F;
constexpr float kWallHeight = 0.38F;
constexpr float kWallThickness = 0.28F;
constexpr float kHighlightInset = 0.06F;
constexpr float kCoverInset = 0.22F;
constexpr float kCoverHeight = 0.16F;
const kr::TacticalGrid kGrid(kColumns, kRows);

using Color = std::array<float, 3>;
constexpr Color kGround{0.36F, 0.33F, 0.28F};
constexpr Color kGroundNearSide{0.23F, 0.21F, 0.18F};
constexpr Color kGroundFarSide{0.18F, 0.17F, 0.15F};
constexpr Color kWallTop{0.56F, 0.54F, 0.46F};
constexpr Color kWallFace{0.39F, 0.37F, 0.32F};
constexpr Color kWallEnd{0.28F, 0.27F, 0.25F};
constexpr Color kSelectedCell{0.70F, 0.53F, 0.30F};
constexpr Color kReachableCell{0.41F, 0.55F, 0.47F};
constexpr Color kRouteCell{0.46F, 0.61F, 0.66F};
constexpr Color kUnitShadow{0.19F, 0.20F, 0.19F};
constexpr Color kUnitTrousers{0.20F, 0.28F, 0.27F};
constexpr Color kUnitJacket{0.71F, 0.48F, 0.27F};
constexpr Color kUnitHead{0.82F, 0.68F, 0.47F};

struct Point {
  float x;
  float y;
};

struct UnitPart {
  float leftTop;
  float rightTop;
  float leftBottom;
  float rightBottom;
  float top;
  float bottom;
  Color color;

  bool contains(Point point) const {
    if (point.y < top || point.y >= bottom) return false;
    const float t = (point.y - top) / (bottom - top);
    return point.x >= std::lerp(leftTop, leftBottom, t) && point.x < std::lerp(rightTop, rightBottom, t);
  }
};

constexpr std::array kUnitParts{
    UnitPart{-0.15F, -0.04F, -0.17F, -0.05F, -0.29F, 0, kUnitTrousers},
    UnitPart{0.04F, 0.15F, 0.06F, 0.17F, -0.29F, 0, kUnitTrousers},
    UnitPart{-0.23F, 0.23F, -0.16F, 0.16F, -0.62F, -0.26F, kUnitJacket},
    UnitPart{-0.10F, 0.10F, -0.10F, 0.10F, -0.82F, -0.66F, kUnitHead},
};
constexpr std::size_t kUnitQuads = 1 + kUnitParts.size();
constexpr std::size_t kVertexCount = (kColumns * kRows * kMaxQuadsPerTile + kSceneQuads + kUnitQuads) * kVerticesPerCell;

struct Layout {
  Point origin;
  float scale;

  Point project(float column, float row, float elevation = 0) const {
    return {origin.x + scale * (column - row), origin.y + scale * ((column + row) / 2.0F - elevation)};
  }

  Point unproject(float x, float y) const {
    const float across = (x - origin.x) / scale;
    const float down = (y - origin.y) * 2.0F / scale;
    return {(across + down) / 2.0F, (down - across) / 2.0F};
  }
};

struct Vertex {
  float x;
  float y;
  Color color;
};

// Fit the 2:1 floor projection in the logical viewport. GPU raster size never enters the layout.
Layout layoutFor(int width, int height) {
  constexpr float extent = kColumns + kRows;
  const float scale = kBoardFraction * std::min(width / extent, height * 2.0F / extent);
  return {{(width - (kColumns - kRows) * scale) / 2.0F, (height - extent * scale / 2.0F) / 2.0F}, scale};
}

Point unitFoot(const Layout& layout, kr::GridCell cell) {
  return layout.project(cell.column + 0.5F, cell.row + 0.5F);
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

std::optional<kr::GridCell> GridRenderer::hitTest(int width, int height, int x, int y, kr::GridCell unitCell) const {
  if (width <= 0 || height <= 0) return std::nullopt;
  const auto layout = layoutFor(width, height);
  if (kGrid.contains(unitCell)) {
    const Point foot = unitFoot(layout, unitCell);
    const Point local{(x - foot.x) / layout.scale, (y - foot.y) / layout.scale};
    // The projected silhouette is drawn on top and receives the hit before the floor underneath it.
    if (std::any_of(kUnitParts.begin(), kUnitParts.end(), [local](const UnitPart& part) { return part.contains(local); })) {
      return unitCell;
    }
  }
  const auto [column, row] = layout.unproject(x, y);
  if (column < 0 || column >= kColumns || row < 0 || row >= kRows) {
    return std::nullopt;
  }
  return kr::GridCell{static_cast<int>(column), static_cast<int>(row)};
}

const kr::TacticalGrid& GridRenderer::map() const { return kGrid; }

void GridRenderer::draw(const wgpu::Queue& queue, const wgpu::RenderPassEncoder& pass, int width, int height,
                        std::optional<kr::GridCell> selected, const kr::TacticalUnit& unit, const kr::MovementRange& range,
                        std::span<const kr::GridCell> blocked, std::span<const kr::GridCell> lastRoute) const {
  if (width <= 0 || height <= 0) return;
  const auto layout = layoutFor(width, height);
  const float scaleX = 2.0F / width;
  const float scaleY = 2.0F / height;
  std::array<Vertex, kVertexCount> data{};
  auto output = data.begin();
  const auto addQuad = [&](Point a, Point b, Point c, Point d, const Color& color) {
    for (const Point point : {a, b, c, c, b, d}) {
      *output++ = Vertex{point.x * scaleX - 1.0F, 1.0F - point.y * scaleY, color};
    }
  };
  const auto addFloor = [&](float left, float top, float right, float bottom, const Color& color) {
    addQuad(layout.project(left, top), layout.project(left, bottom),
            layout.project(right, top), layout.project(right, bottom), color);
  };

  const Point near = layout.project(kColumns, kRows);
  const Point nearLow = layout.project(kColumns, kRows, kFloorDepth);
  addQuad(layout.project(0, kRows), layout.project(0, kRows, kFloorDepth), near, nearLow, kGroundNearSide);
  addQuad(layout.project(kColumns, 0), layout.project(kColumns, 0, kFloorDepth), near, nearLow, kGroundFarSide);
  addFloor(0, 0, kColumns, kRows, kGround);

  // The wall segments stand beyond the playable cells and frame the open floor.
  const auto addWall = [&](float left, float right) {
    addQuad(layout.project(left, 0), layout.project(left, 0, kWallHeight),
            layout.project(right, 0), layout.project(right, 0, kWallHeight), kWallFace);
    addQuad(layout.project(left, 0, kWallHeight), layout.project(left, -kWallThickness, kWallHeight),
            layout.project(right, 0, kWallHeight), layout.project(right, -kWallThickness, kWallHeight), kWallTop);
    addQuad(layout.project(right, 0), layout.project(right, -kWallThickness),
            layout.project(right, 0, kWallHeight), layout.project(right, -kWallThickness, kWallHeight), kWallEnd);
  };
  addWall(0.0F, 2.5F);
  addWall(4.0F, 5.2F);
  addWall(6.6F, kColumns);

  // Keep the entire projected cover shape inside the cell it blocks.
  const auto addCover = [&](kr::GridCell cell) {
    const float left = cell.column + kCoverInset;
    const float right = cell.column + 1 - kCoverInset;
    const float top = cell.row + kCoverInset;
    const float bottom = cell.row + 1 - kCoverInset;
    const Point corner = layout.project(right, bottom, kCoverHeight);
    addQuad(layout.project(left, bottom), layout.project(left, bottom, kCoverHeight),
            layout.project(right, bottom), corner, kWallFace);
    addQuad(layout.project(right, top), layout.project(right, top, kCoverHeight),
            layout.project(right, bottom), corner, kWallEnd);
    addQuad(layout.project(left, top, kCoverHeight), layout.project(left, bottom, kCoverHeight),
            layout.project(right, top, kCoverHeight), corner, kWallTop);
  };

  for (int row = 0; row < kRows; ++row) {
    for (int column = 0; column < kColumns; ++column) {
      const kr::GridCell cell{column, row};
      if (std::find(blocked.begin(), blocked.end(), cell) != blocked.end()) {
        addCover(cell);
        continue;
      }

      const bool onRoute = std::find(lastRoute.begin(), lastRoute.end(), cell) != lastRoute.end();
      const bool reachable = range.costTo(cell).value_or(0) > 0;
      if (selected != cell && !onRoute && !reachable) continue;

      const auto& color = selected == cell ? kSelectedCell : (onRoute ? kRouteCell : kReachableCell);
      addFloor(column + kHighlightInset, row + kHighlightInset,
               column + 1 - kHighlightInset, row + 1 - kHighlightInset, color);
    }
  }

  // The original unit silhouette is upright over its map-cell footprint.
  if (kGrid.contains(unit.cell)) {
    constexpr float shadowInset = 0.22F;
    addFloor(unit.cell.column + shadowInset, unit.cell.row + shadowInset,
             unit.cell.column + 1 - shadowInset, unit.cell.row + 1 - shadowInset, kUnitShadow);
    const Point foot = unitFoot(layout, unit.cell);
    const auto actorPoint = [&](float x, float y) {
      return Point{foot.x + x * layout.scale, foot.y + y * layout.scale};
    };
    for (const UnitPart& part : kUnitParts) {
      addQuad(actorPoint(part.leftTop, part.top), actorPoint(part.leftBottom, part.bottom),
              actorPoint(part.rightTop, part.top), actorPoint(part.rightBottom, part.bottom), part.color);
    }
  }

  const auto vertexCount = static_cast<uint32_t>(output - data.begin());
  queue.WriteBuffer(vertices_, 0, data.data(), vertexCount * sizeof(Vertex));
  pass.SetPipeline(pipeline_);
  pass.SetVertexBuffer(0, vertices_);
  pass.Draw(vertexCount);
}
