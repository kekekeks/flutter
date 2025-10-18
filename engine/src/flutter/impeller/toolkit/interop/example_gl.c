// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <assert.h>
#include <stdio.h>

#include "example.h"

void GLFWErrorCallback(int error, const char* description) {
  // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
  fprintf(stderr, "GLFW Error (%d): %s\n", error, description);
  fflush(stderr);
}

void* ProcAddressCallback(const char* proc_name, void* user_data) {
  return glfwGetProcAddress(proc_name);
}

int main(int argc, char const* argv[]) {
  glfwSetErrorCallback(GLFWErrorCallback);
  [[maybe_unused]] int result = glfwInit();
  assert(result == GLFW_TRUE);

  if (glfwGetPlatform() == GLFW_PLATFORM_COCOA) {
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    fprintf(stderr,
            "OpenGL(ES) is not available on macOS. Please use Metal or Vulkan "
            "instead.\n");
    fflush(stderr);
    return -1;
  }

  glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);

  GLFWwindow* window =
      glfwCreateWindow(800, 600, "Impeller Example (OpenGL)", NULL, NULL);
  assert(window != NULL);

  int framebuffer_width, framebuffer_height;
  glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);

  // The GL context must be current on the calling thread.
  glfwMakeContextCurrent(window);

  ImpellerContext context = ImpellerContextCreateOpenGLESNew(
      IMPELLER_VERSION, ProcAddressCallback, NULL);
  assert(context != NULL);

  ImpellerISize surface_size = {};
  surface_size.width = framebuffer_width;
  surface_size.height = framebuffer_height;

  ImpellerSurface surface = ImpellerSurfaceCreateWrappedFBONew(
      context, 0u, kImpellerPixelFormatRGBA8888, &surface_size);
  assert(surface != NULL);

  ImpellerExampleInit(window, context);

  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();
    ImpellerExampleRenderFrame(surface, framebuffer_width, framebuffer_height);
    glfwSwapBuffers(window);
  }

  ImpellerExampleDeinit();
  ImpellerSurfaceRelease(surface);
  ImpellerContextRelease(context);

  glfwMakeContextCurrent(NULL);

  glfwDestroyWindow(window);

  glfwTerminate();
  return 0;
}
