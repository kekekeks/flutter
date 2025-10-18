// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FLUTTER_IMPELLER_TOOLKIT_INTEROP_EXAMPLE_H_
#define FLUTTER_IMPELLER_TOOLKIT_INTEROP_EXAMPLE_H_

#include "GLFW/glfw3.h"
#include "impeller.h"

#if defined(__cplusplus)
extern "C" {
#endif

typedef struct ExampleSceneImpl_ {
  void* (*init)(GLFWwindow* window, ImpellerContext context);
  void (*deinit)(void* state);
  void (*render_frame)(void* state,
                       ImpellerSurface surface,
                       int width,
                       int height);
} ExampleSceneImpl;

extern ExampleSceneImpl MMarkExampleScene;
extern void ImpellerExampleInit(GLFWwindow* window, ImpellerContext context);
extern void ImpellerExampleDeinit();
extern void ImpellerExampleRenderFrame(ImpellerSurface surface,
                                       int width,
                                       int height);

#if defined(__cplusplus)
}  // extern "C"
#endif

#endif  // FLUTTER_IMPELLER_TOOLKIT_INTEROP_EXAMPLE_H_
