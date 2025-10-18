// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <assert.h>
#include <stdio.h>

#define GLFW_INCLUDE_VULKAN
#include "example.h"

void GLFWErrorCallback(int error, const char* description) {
  // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
  fprintf(stderr, "GLFW Error (%d): %s\n", error, description);
  fflush(stderr);
}

void* ProcAddressCallback(void* vulkan_instance,
                          const char* vulkan_proc_name,
                          void* user_data) {
  return glfwGetInstanceProcAddress(vulkan_instance, vulkan_proc_name);
}

int main(int argc, char const* argv[]) {
  glfwSetErrorCallback(GLFWErrorCallback);
  [[maybe_unused]] int result = glfwInit();
  assert(result == GLFW_TRUE);

  if (!glfwVulkanSupported()) {
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    fprintf(stderr, "Vulkan is not supported on this platform.\n");
    fflush(stderr);
    return -1;
  }

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  GLFWwindow* window =
      glfwCreateWindow(800, 600, "Impeller Example (Vulkan)", NULL, NULL);
  assert(window != NULL);

  ImpellerContextVulkanSettings vulkan_settings = {};
  vulkan_settings.proc_address_callback = &ProcAddressCallback;
  vulkan_settings.enable_vulkan_validation = true;
  ImpellerContext context =
      ImpellerContextCreateVulkanNew(IMPELLER_VERSION, &vulkan_settings);
  assert(context != NULL);

  ImpellerContextVulkanInfo info = {};
  [[maybe_unused]] bool info_result =
      ImpellerContextGetVulkanInfo(context, &info);
  assert(!!info_result);

  if (glfwGetPhysicalDevicePresentationSupport(
          info.vk_instance, info.vk_physical_device,
          info.graphics_queue_family_index) != GLFW_TRUE) {
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    fprintf(stderr, "Queue does not support presentation.\n");
    fflush(stderr);
    return -1;
  }

  VkSurfaceKHR vulkan_surface_khr;
  VkResult error = glfwCreateWindowSurface(info.vk_instance, window, NULL,
                                           &vulkan_surface_khr);
  if (error) {
    // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
    fprintf(stderr, "Could not create Vulkan surface for presentation.\n");
    fflush(stderr);
    return -1;
  }

  int framebuffer_width, framebuffer_height;
  glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
  ImpellerVulkanSwapchain swapchain =
      ImpellerVulkanSwapchainCreateNew(context, vulkan_surface_khr);
  assert(swapchain != NULL);

  ImpellerExampleInit(window, context);

  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    ImpellerSurface surface =
        ImpellerVulkanSwapchainAcquireNextSurfaceNew(swapchain);
    assert(surface != NULL);
    ImpellerExampleRenderFrame(surface, framebuffer_width, framebuffer_height);
    ImpellerSurfacePresent(surface);
    ImpellerSurfaceRelease(surface);
  }

  ImpellerExampleDeinit();
  ImpellerVulkanSwapchainRelease(swapchain);
  ImpellerContextRelease(context);

  glfwMakeContextCurrent(NULL);

  glfwDestroyWindow(window);

  glfwTerminate();
  return 0;
}
