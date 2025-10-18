// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FLUTTER_IMPELLER_TOOLKIT_INTEROP_EXAMPLE_H
#define FLUTTER_IMPELLER_TOOLKIT_INTEROP_EXAMPLE_H

#include "GLFW/glfw3.h"
#include "impeller.h"

#if defined(__cplusplus)
extern "C" {
#endif

extern void ImpellerExampleInit(GLFWwindow* window, ImpellerContext context);
extern void ImpellerExampleDeinit();
extern void ImpellerExampleRenderFrame(ImpellerSurface surface, int width, int height);

#if defined(__cplusplus)
}  // extern "C"
#endif

#endif //FLUTTER_IMPELLER_TOOLKIT_INTEROP_EXAMPLE_H
