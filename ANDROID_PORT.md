# Android64 port notes

Target: GD 2.2091, Geode SDK 6.x, Android arm64, GPU/driver with OpenGL ES 3.1+.

## What changed
- `src/gl.*`: ES 3.1 functions loaded with eglGetProcAddress; checks GL_VERSION and
  the real SSBO limits (14 compute blocks, 5 vertex blocks, 16 bindings). If the GPU
  can't do it, Bismuth stays off and shows an alert.
- `src/renderer/Shader.cpp` + `ShaderPreprocessor.hpp`: glslang removed. `#include` is
  resolved by our own preprocessor, GLSL text goes straight to the driver
  (`#version 310 es` on Android, `430` on Windows).
- `resources/shaders/*`: made valid GLSL ES 3.10 (unsigned literals, no `##`),
  validated with glslangValidator for both ES 3.10 and desktop 4.30.
- `ObjectBatch.cpp`: `glMemoryBarrier` after the culling compute, own VAO bound
  for indirect draws, multi-draw replaced by a loop when GL_EXT_multi_draw_indirect
  is missing (fewer work groups are used in that case).
- Buffers are never mapped (CPU shadow copy + glBufferSubData).
- Disabled on Android: OpenCL core count, overdraw view, difference mode, profiler/GPU timer.
- "GPU core count" setting still works; 0 = phone-friendly default.

## Not tested
Nothing here was compiled against the Android NDK or run on a device.
Build with GitHub Actions (Android64 is enabled in the workflow).
