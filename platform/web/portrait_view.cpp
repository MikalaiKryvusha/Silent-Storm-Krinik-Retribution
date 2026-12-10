#include "portrait_view.h"

#include <emscripten/html5.h>

#include <algorithm>
#include <cmath>

namespace kr::web {

bool PortraitView::initialize(const wgpu::Instance& instance, const wgpu::Adapter& adapter, const wgpu::Device& device,
                              const MissionCamera& camera, std::array<unsigned, 2> screen, std::array<unsigned, 2> crop) {
  if (surface_) return true;
  std::array<float, 16> projection;
  if (!crop[0] || !crop[1] || !missionViewProjection(camera, screen[0], screen[1], projection)) return false;
  // The original unit viewer projects into the virtual screen and clips the
  // centered result to the portrait rectangle.
  const float scaleX = static_cast<float>(screen[0]) / crop[0];
  const float scaleY = static_cast<float>(screen[1]) / crop[1];
  for (std::size_t column = 0; column < 4; ++column) {
    projection[column * 4] *= scaleX;
    projection[column * 4 + 1] *= scaleY;
  }

  wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector canvas{};
  canvas.selector = "#native-hud-portrait";
  wgpu::SurfaceDescriptor description{};
  description.nextInChain = &canvas;
  const auto surface = instance.CreateSurface(&description);
  if (!surface) return false;
  wgpu::SurfaceCapabilities capabilities{};
  surface.GetCapabilities(adapter, &capabilities);
  if (!capabilities.formatCount || !capabilities.formats) return false;
  const auto format = capabilities.formats[0];
  wgpu::BufferDescriptor uniform{};
  uniform.size = sizeof(projection);
  uniform.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
  const auto projectionBuffer = device.CreateBuffer(&uniform);
  device.GetQueue().WriteBuffer(projectionBuffer, 0, projection.data(), sizeof(projection));
  if (!actor_.initialize(device, format, projectionBuffer, std::array<float, 3>{})) return false;
  format_ = format;
  surface_ = surface;
  return true;
}

void PortraitView::draw(const wgpu::Device& device, const wgpu::Queue& queue, const wgpu::CommandEncoder& encoder) {
  if (!surface_) return;
  double cssWidth = 0, cssHeight = 0;
  emscripten_get_element_css_size("#native-hud-portrait", &cssWidth, &cssHeight);
  if (cssWidth <= 0 || cssHeight <= 0) return;
  const double scale = emscripten_get_device_pixel_ratio();
  const auto width = static_cast<unsigned>(std::max(1.0, std::round(cssWidth * scale)));
  const auto height = static_cast<unsigned>(std::max(1.0, std::round(cssHeight * scale)));
  if (width != width_ || height != height_) {
    emscripten_set_canvas_element_size("#native-hud-portrait", width, height);
    wgpu::SurfaceConfiguration surfaceConfig{};
    surfaceConfig.device = device;
    surfaceConfig.format = format_;
    surfaceConfig.width = width;
    surfaceConfig.height = height;
    surfaceConfig.presentMode = wgpu::PresentMode::Fifo;
    surfaceConfig.alphaMode = wgpu::CompositeAlphaMode::Premultiplied;
    surface_.Configure(&surfaceConfig);

    wgpu::TextureDescriptor depth{};
    depth.format = wgpu::TextureFormat::Depth24Plus;
    depth.usage = wgpu::TextureUsage::RenderAttachment;
    depth.size = {width, height, 1};
    depth_ = device.CreateTexture(&depth).CreateView();
    width_ = width;
    height_ = height;
  }

  wgpu::SurfaceTexture current{};
  surface_.GetCurrentTexture(&current);
  if (!current.texture) return;
  wgpu::RenderPassColorAttachment color{};
  color.view = current.texture.CreateView();
  color.loadOp = wgpu::LoadOp::Clear;
  color.storeOp = wgpu::StoreOp::Store;
  color.clearValue = {0, 0, 0, 0};
  wgpu::RenderPassDepthStencilAttachment depth{};
  depth.view = depth_;
  depth.depthLoadOp = wgpu::LoadOp::Clear;
  depth.depthStoreOp = wgpu::StoreOp::Discard;
  depth.depthClearValue = 1;
  wgpu::RenderPassDescriptor description{};
  description.colorAttachmentCount = 1;
  description.colorAttachments = &color;
  description.depthStencilAttachment = &depth;
  const auto pass = encoder.BeginRenderPass(&description);
  actor_.drawSavedPose(queue, pass);
  pass.End();
}

}  // namespace kr::web
