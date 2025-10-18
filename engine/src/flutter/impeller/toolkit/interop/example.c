// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "example.h"
#include <assert.h>
#include <stdlib.h>

typedef struct ExampleScene_ {
  ExampleSceneImpl* impl;
  void* state;
} ExampleScene;

typedef struct RectSceneState_ {
  ImpellerDisplayList dl;
} RectSceneState;

static void* RectSceneInit(GLFWwindow* window, ImpellerContext context) {
  RectSceneState* state = malloc(sizeof(RectSceneState));
  ImpellerDisplayListBuilder builder = ImpellerDisplayListBuilderNew(NULL);
  ImpellerPaint paint = ImpellerPaintNew();

  // Clear the background to a white color.
  ImpellerColor clear_color = {1.0, 1.0, 1.0, 1.0};
  ImpellerPaintSetColor(paint, &clear_color);
  ImpellerDisplayListBuilderDrawPaint(builder, paint);

  // Draw a red box.
  ImpellerColor box_color = {1.0, 0.0, 0.0, 1.0};
  ImpellerPaintSetColor(paint, &box_color);
  ImpellerRect box_rect = {10, 10, 100, 100};
  ImpellerDisplayListBuilderDrawRect(builder, &box_rect, paint);

  state->dl = ImpellerDisplayListBuilderCreateDisplayListNew(builder);

  ImpellerPaintRelease(paint);
  ImpellerDisplayListBuilderRelease(builder);
  return state;
}

static void RectSceneDeinit(void* state_ptr) {
  RectSceneState* state = (RectSceneState*)state_ptr;
  ImpellerDisplayListRelease(state->dl);
  free(state);
}

static void RectSceneRenderFrame(void* state_ptr,
                                 ImpellerSurface surface,
                                 int width,
                                 int height) {
  RectSceneState* state = (RectSceneState*)state_ptr;
  ImpellerSurfaceDrawDisplayList(surface, state->dl);
}

static ExampleSceneImpl RectExampleScene = {
    .init = RectSceneInit,
    .deinit = RectSceneDeinit,
    .render_frame = RectSceneRenderFrame,
};

static ExampleSceneImpl* ExampleScenes[] = {
    &MMarkExampleScene,
    &RectExampleScene,
};

static GLFWwindow* window_ = NULL;
static ImpellerContext context_ = NULL;

static ExampleScene* current_scene_ = NULL;
static int32_t current_index = 0;

static void ResetCurrentScene() {
  if (current_scene_ != NULL) {
    current_scene_->impl->deinit(current_scene_->state);
    free(current_scene_);
    current_scene_ = NULL;
  }
}

static void SetCurrentScene(int32_t index,
                            GLFWwindow* window,
                            ImpellerContext context) {
  ResetCurrentScene();

  current_scene_ = malloc(sizeof(ExampleScene));
  current_scene_->impl = ExampleScenes[index];
  current_scene_->state = current_scene_->impl->init(window, context);
}

static void NextScene() {
  current_index =
      (current_index + 1) % (sizeof(ExampleScenes) / sizeof(ExampleSceneImpl*));
  SetCurrentScene(current_index, window_, context_);
}

static void PreviousScene() {
  current_index = (current_index +
                   (sizeof(ExampleScenes) / sizeof(ExampleSceneImpl*)) - 1) %
                  (sizeof(ExampleScenes) / sizeof(ExampleSceneImpl*));
  SetCurrentScene(current_index, window_, context_);
}

static void GlfwKeyCallback(GLFWwindow* window,
                            int key,
                            int scancode,
                            int action,
                            int mods) {
  if (action != GLFW_PRESS) {
    return;
  }
  if (key == GLFW_KEY_RIGHT) {
    NextScene();
  } else if (key == GLFW_KEY_LEFT) {
    PreviousScene();
  }
}

extern void ImpellerExampleInit(GLFWwindow* window, ImpellerContext context) {
  window_ = window;
  context_ = context;
  SetCurrentScene(0, window, context);
  glfwSetKeyCallback(window, GlfwKeyCallback);
}

extern void ImpellerExampleDeinit() {
  ResetCurrentScene();
}

extern void ImpellerExampleRenderFrame(ImpellerSurface surface,
                                       int width,
                                       int height) {
  if (current_scene_ == NULL) {
    return;
  }
  current_scene_->impl->render_frame(current_scene_->state, surface, width,
                                     height);
}