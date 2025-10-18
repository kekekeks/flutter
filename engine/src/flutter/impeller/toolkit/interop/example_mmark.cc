// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// DISCLAIMER: THIS FILE IS PORTED BY AI from
// https://github.com/linebender/vello/blob/459e0a7b1fa328d8b6adeea0c31a2069621a85d0/examples/scenes/src/mmark.rs
//  Copyright 2023 the Vello Authors
//  SPDX-License-Identifier: Apache-2.0 OR MIT

//! A benchmark based on MotionMark 1.2's path benchmark.
//! This is roughly comparable to:
//!
//! <https://browserbench.org/MotionMark1.2/developer.html?warmup-length=2000&warmup-frame-count=30&first-frame-minimum-length=0&test-interval=15&display=minimal&tiles=big&controller=adaptive&frame-rate=50&time-measurement=performance&suite-name=MotionMark&test-name=Paths&complexity=1>
//!
//! However, at this point it cannot be directly compared, as we don't
//! accurately implement the stroke style parameters, and it has not been
//! carefully validated.

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <cmath>
#include <map>
#include <mutex>
#include <vector>
#include "example.h"
#include "impeller.hpp"

static const int kWidth = 1600;
static const int kHeight = 900;
static const int kGridWidth = 80;
static const int kGridHeight = 40;

namespace IMPELLER_HPP_NAMESPACE {
ProcTable gGlobalProcTable;
}
static const ImpellerColor kColors[] = {
    {0x10 / 255.0f, 0x10 / 255.0f, 0x10 / 255.0f, 1.0f,
     kImpellerColorSpaceSRGB},
    {0x80 / 255.0f, 0x80 / 255.0f, 0x80 / 255.0f, 1.0f,
     kImpellerColorSpaceSRGB},
    {0xc0 / 255.0f, 0xc0 / 255.0f, 0xc0 / 255.0f, 1.0f,
     kImpellerColorSpaceSRGB},
    {0x10 / 255.0f, 0x10 / 255.0f, 0x10 / 255.0f, 1.0f,
     kImpellerColorSpaceSRGB},
    {0x80 / 255.0f, 0x80 / 255.0f, 0x80 / 255.0f, 1.0f,
     kImpellerColorSpaceSRGB},
    {0xc0 / 255.0f, 0xc0 / 255.0f, 0xc0 / 255.0f, 1.0f,
     kImpellerColorSpaceSRGB},
    {0xe0 / 255.0f, 0x10 / 255.0f, 0x40 / 255.0f, 1.0f,
     kImpellerColorSpaceSRGB},
};

static const int kColorsCount = sizeof(kColors) / sizeof(kColors[0]);

typedef struct {
  int item1;
  int item2;
} Offset;

static const Offset kOffsets[] = {{-4, 0}, {2, 0}, {1, -2}, {1, 2}};

static const int kOffsetsCount = sizeof(kOffsets) / sizeof(kOffsets[0]);

typedef struct {
  int x;
  int y;
} GridPoint;

typedef enum {
  kSegmentTypeLine,
  kSegmentTypeQuad,
  kSegmentTypeCubic
} SegmentType;

typedef struct {
  SegmentType type;
  ImpellerPoint start;
  ImpellerPoint end;
  ImpellerPoint control1;
  ImpellerPoint control2;
  int color_index;
  float width;
  bool is_split;
  GridPoint grid_point;
} Element;

typedef struct {
  std::vector<Element>* elements;
  unsigned int rng_state;
} MMarkSceneState;

// Simple rand() wrapper for portability
static unsigned int RandNext(unsigned int* state) {
  *state = *state * 1103515245 + 12345;
  return (*state / 65536) % 32768;
}

static float RandFloat(unsigned int* state) {
  return RandNext(state) / 32768.0f;
}

static int RandInt(unsigned int* state, int max) {
  return RandNext(state) % max;
}

static ImpellerPoint GridPointToCoordinate(GridPoint gp) {
  float scale_x = kWidth / (float)(kGridWidth + 1);
  float scale_y = kHeight / (float)(kGridHeight + 1);
  ImpellerPoint result = {(gp.x + 0.5f) * scale_x,
                          100.0f + (gp.y + 0.5f) * scale_y};
  return result;
}

static GridPoint GridPointRandomPoint(GridPoint gp, unsigned int* rng_state) {
  Offset offset = kOffsets[RandInt(rng_state, kOffsetsCount)];
  int x = gp.x + offset.item1;
  if (x < 0 || x > kGridWidth) {
    x -= offset.item1 * 2;
  }

  int y = gp.y + offset.item2;
  if (y < 0 || y > kGridHeight) {
    y -= offset.item2 * 2;
  }

  GridPoint result = {x, y};
  return result;
}

static Element ElementNewRandom(GridPoint last, unsigned int* rng_state) {
  Element element;
  int seg_type = RandInt(rng_state, 4);
  GridPoint next = GridPointRandomPoint(last, rng_state);

  element.start = GridPointToCoordinate(last);
  element.color_index = RandInt(rng_state, kColorsCount);
  float rand_val = RandFloat(rng_state);
  element.width = powf(rand_val, 5.0f) * 20.0f + 1.0f;
  element.is_split = RandFloat(rng_state) > 0.5f;

  if (seg_type < 2) {
    element.type = kSegmentTypeLine;
    element.end = GridPointToCoordinate(next);
    element.grid_point = next;
  } else if (seg_type < 3) {
    GridPoint p2 = GridPointRandomPoint(next, rng_state);
    element.type = kSegmentTypeQuad;
    element.control1 = GridPointToCoordinate(next);
    element.end = GridPointToCoordinate(p2);
    element.grid_point = p2;
  } else {
    GridPoint p2 = GridPointRandomPoint(next, rng_state);
    GridPoint p3 = GridPointRandomPoint(next, rng_state);
    element.type = kSegmentTypeCubic;
    element.control1 = GridPointToCoordinate(next);
    element.control2 = GridPointToCoordinate(p2);
    element.end = GridPointToCoordinate(p3);
    element.grid_point = p3;
  }

  return element;
}

static void MMarkSceneResize(MMarkSceneState* state, size_t n) {
  if (n < state->elements->size()) {
    state->elements->resize(n);
  } else if (n > state->elements->size()) {
    GridPoint last = !state->elements->empty()
                         ? state->elements->back().grid_point
                         : GridPoint{kGridWidth / 2, kGridHeight / 2};

    state->elements->reserve(n);

    for (size_t i = state->elements->size(); i < n; i++) {
      Element element = ElementNewRandom(last, &state->rng_state);
      last = element.grid_point;
      state->elements->push_back(element);
    }
  }
}

static void SetupImpellerHPPProcTableOnce() {
  static std::once_flag sOnceFlag;
  std::call_once(sOnceFlag, []() {
    std::map<std::string, void*> proc_map;
#define IMPELLER_HPP_PROC(name) \
  proc_map[#name] = reinterpret_cast<void*>(&name);
    IMPELLER_HPP_EACH_PROC(IMPELLER_HPP_PROC)
#undef IMPELLER_HPP_PROC
    impeller::hpp::gGlobalProcTable.Initialize(
        [&](auto name) { return proc_map.at(name); });
  });
}

static void* MMarkSceneInit(GLFWwindow* window, ImpellerContext context) {
  SetupImpellerHPPProcTableOnce();
  auto* state = new MMarkSceneState();
  state->elements = new std::vector<Element>();
  state->rng_state = (unsigned int)time(NULL);
  return state;
}

static void MMarkSceneDeinit(void* state_ptr) {
  auto* state = (MMarkSceneState*)state_ptr;
  delete state->elements;
  delete state;
}

static void MMarkSceneRenderFrame(void* state_ptr,
                                  ImpellerSurface surface_c,
                                  int width,
                                  int height) {
  impeller::hpp::Surface surface(surface_c);
  auto* state = (MMarkSceneState*)state_ptr;

  // For now, use a fixed complexity
  int complexity = 12;
  size_t n =
      complexity < 10 ? (complexity + 1) * 1000 : (complexity - 8) * 10000;
  if (n > 120000)
    n = 120000;

  MMarkSceneResize(state, n);

  impeller::hpp::DisplayListBuilder builder;
  if (!builder)
    return;

  builder.Scale((float)width / kWidth, (float)height / kHeight);

  impeller::hpp::Paint paint;
  if (!paint)
    return;

  paint.SetDrawStyle(kImpellerDrawStyleStroke)
      .SetStrokeCap(kImpellerStrokeCapRound)
      .SetStrokeJoin(kImpellerStrokeJoinRound);

  impeller::hpp::PathBuilder path_builder;
  if (!path_builder)
    return;

  int color_index = -1;

  for (size_t i = 0; i < state->elements->size(); i++) {
    Element* element = &(*state->elements)[i];

    // Start new path if needed
    if (i == 0 || (*state->elements)[i - 1].is_split) {
      path_builder.MoveTo(element->start);
    }

    // Add segment
    switch (element->type) {
      case kSegmentTypeLine:
        path_builder.LineTo(element->end);
        break;
      case kSegmentTypeQuad:
        path_builder.QuadraticCurveTo(element->control1, element->end);
        break;
      case kSegmentTypeCubic:
        path_builder.CubicCurveTo(element->control1, element->control2,
                                  element->end);
        break;
    }

    // Draw path if split or last element
    if (element->is_split || i == state->elements->size() - 1) {
      impeller::hpp::Path path = path_builder.Build(kImpellerFillTypeNonZero);
      path_builder = impeller::hpp::PathBuilder();

      if (path) {
        if (color_index != element->color_index) {
          color_index = element->color_index;
          paint.SetColor(kColors[color_index]);
        }

        paint.SetStrokeWidth(element->width);
        builder.DrawPath(path, paint);
      }

      // Start new path for next segment if not last
      if (i < state->elements->size() - 1) {
        path_builder.MoveTo(element->end);
      }
    }

    // Randomly toggle split
    if (RandFloat(&state->rng_state) > 0.995f) {
      element->is_split = !element->is_split;
    }
  }

  impeller::hpp::DisplayList display_list = builder.Build();
  if (display_list) {
    surface.Draw(display_list);
  }
}

ExampleSceneImpl MMarkExampleScene = {
    .init = MMarkSceneInit,
    .deinit = MMarkSceneDeinit,
    .render_frame = MMarkSceneRenderFrame,
};