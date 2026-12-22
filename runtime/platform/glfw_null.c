/* GLFW with only its null platform: windows without a display server, rendered
 * through EGL. Used by automated tests (cmake -DPG_NULL_WINDOW=ON); the rest of
 * the runtime is identical to the desktop build. */
#define _GNU_SOURCE
#include "external/glfw/src/init.c"
#include "external/glfw/src/platform.c"
#include "external/glfw/src/context.c"
#include "external/glfw/src/monitor.c"
#include "external/glfw/src/window.c"
#include "external/glfw/src/input.c"
#include "external/glfw/src/vulkan.c"

/* Mesa offers a surfaceless platform, for which GLFW creates pbuffers. Other
 * drivers (SwiftShader) get a pbuffer here, instead of a window surface. */
#ifndef EGL_WIDTH
#define EGL_WIDTH 0x3057
#define EGL_HEIGHT 0x3056
#endif
#undef eglCreateWindowSurface
#define eglCreateWindowSurface(display, config, native, attribs) null_surface(window, display, config)
static EGLSurface null_surface(_GLFWwindow *window, EGLDisplay display, EGLConfig config) {
  int size[2];
  _glfw.platform.getFramebufferSize(window, &size[0], &size[1]);
  EGLint attribs[] = {EGL_WIDTH, size[0], EGL_HEIGHT, size[1], EGL_NONE};
  return eglCreatePbufferSurface(display, config, attribs);
}
#include "external/glfw/src/egl_context.c"
#include "external/glfw/src/osmesa_context.c"
#include "external/glfw/src/null_init.c"
#include "external/glfw/src/null_monitor.c"
#include "external/glfw/src/null_window.c"
#include "external/glfw/src/null_joystick.c"
#include "external/glfw/src/posix_module.c"
#include "external/glfw/src/posix_thread.c"
#include "external/glfw/src/posix_time.c"
#include "external/glfw/src/posix_poll.c"

__attribute__((constructor)) static void select_null_platform(void) {
  glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
}
