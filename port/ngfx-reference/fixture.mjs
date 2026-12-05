// Author a WebGPU reference for an indexed color-modulation operation without game assets.
// [TESTED: 2026-12-06 · authored BGRA register readback · testcases/reports/2026-12-06_ngfx_reference.md]
const extent = 64;
const pixelBytes = 4;
const bytesPerRow = extent * pixelBytes;
const target = 'bgra8unorm';
const clear = [160, 150, 84, 255].map(channel => channel / 255);
const bgra = [85, 153, 102, 255];
const positionSize = 4;
const stride = 36;
const packedColorOffset = 28;
const reserved = 512;
const positions = [[-1, 1, 0], [-1, -1, 0], [1, -1, 0], [1, 1, 0]];
const indices = new Uint32Array([0, 1, 2, 0, 2, 3]);

const shader = `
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
`;

function packVertices() {
  const buffer = new ArrayBuffer(positions.length * stride);
  const components = new DataView(buffer);
  const bytes = new Uint8Array(buffer);
  positions.forEach((position, index) => {
    const vertexOffset = index * stride;
    position.forEach((value, component) => components.setFloat32(vertexOffset + component * positionSize, value, true));
    bytes.set(bgra, vertexOffset + packedColorOffset);
  });
  return buffer;
}

function showReadback(bgraPixels) {
  const rgba = new Uint8ClampedArray(bgraPixels.length);
  for (let offset = 0; offset < rgba.length; offset += pixelBytes) {
    rgba.set([bgraPixels[offset + 2], bgraPixels[offset + 1], bgraPixels[offset], bgraPixels[offset + 3]], offset);
  }
  const canvas = document.querySelector('canvas');
  canvas.width = canvas.height = extent;
  canvas.getContext('2d').putImageData(new ImageData(rgba, extent, extent), 0, 0);

  const colors = new Map();
  let samples = 0;
  for (let y = 28; y < 36; y++) {
    for (let x = 28; x < 36; x++) {
      const offset = y * bytesPerRow + x * pixelBytes;
      const color = [...rgba.subarray(offset, offset + pixelBytes)];
      colors.set(color.join(','), color);
      samples++;
    }
  }
  return { samples, colors: [...colors.values()] };
}

export async function runReference(testCase) {
  const adapter = await navigator.gpu?.requestAdapter();
  if (!adapter) return { error: { type: 'AdapterUnavailable', message: 'WebGPU adapter unavailable' } };

  const device = await adapter.requestDevice();
  try {
    return await renderReference(device, adapter.info, testCase);
  } finally {
    device.destroy();
  }
}

async function renderReference(device, adapterInfo, testCase) {
  device.pushErrorScope('validation');
  const texture = device.createTexture({
    size: [extent, extent], format: target, usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.COPY_SRC,
  });
  const view = texture.createView();
  const vertices = packVertices();
  const vertexBuffer = device.createBuffer({ size: reserved * stride, usage: GPUBufferUsage.VERTEX | GPUBufferUsage.COPY_DST });
  device.queue.writeBuffer(vertexBuffer, 0, vertices);
  const indexBuffer = device.createBuffer({ size: indices.byteLength, usage: GPUBufferUsage.INDEX | GPUBufferUsage.COPY_DST });
  device.queue.writeBuffer(indexBuffer, 0, indices);
  const readback = device.createBuffer({ size: extent * bytesPerRow, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ });
  const module = device.createShaderModule({ code: shader });
  const pipeline = device.createRenderPipeline({
    layout: 'auto',
    vertex: { module, entryPoint: 'vertexMain', buffers: [{ arrayStride: stride, attributes: [
      { shaderLocation: 0, offset: 0, format: 'float32x3' },
      { shaderLocation: 1, offset: packedColorOffset, format: 'unorm8x4-bgra' },
    ] }] },
    fragment: { module, entryPoint: 'fragmentMain', targets: [{ format: target, blend: {
      color: { srcFactor: 'zero', dstFactor: 'src' },
      alpha: { srcFactor: 'zero', dstFactor: 'src-alpha' },
    } }] },
    primitive: { topology: 'triangle-list' },
  });

  // The modulation pass loads an already initialized target so the blend has a destination.
  const encoder = device.createCommandEncoder();
  encoder.beginRenderPass({ colorAttachments: [{ view, loadOp: 'clear', storeOp: 'store', clearValue: clear }] }).end();
  let draws = 0;
  if (testCase !== 'omit-draw') {
    const pass = encoder.beginRenderPass({ colorAttachments: [{ view, loadOp: 'load', storeOp: 'store' }] });
    pass.setPipeline(pipeline);
    pass.setVertexBuffer(0, vertexBuffer);
    if (testCase !== 'omit-index') pass.setIndexBuffer(indexBuffer, 'uint32');
    pass.drawIndexed(indices.length);
    draws++;
    pass.end();
  }
  encoder.copyTextureToBuffer({ texture }, { buffer: readback, bytesPerRow }, [extent, extent]);
  device.queue.submit([encoder.finish()]);
  const error = await device.popErrorScope();
  if (error) return { error: { type: error.constructor.name, message: error.message } };

  await readback.mapAsync(GPUMapMode.READ);
  const pixels = showReadback(new Uint8Array(readback.getMappedRange()));
  readback.unmap();
  return {
    dpr: devicePixelRatio, target,
    adapter: { vendor: adapterInfo.vendor, architecture: adapterInfo.architecture, description: adapterInfo.description },
    geometry: { reserved, vertices: positions.length, vertexBytes: vertices.byteLength, indices: indices.length,
      indexBytes: indices.byteLength, draws },
    ...pixels,
  };
}
