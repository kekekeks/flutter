// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "impeller/toolkit/interop/backend/gles/reactor_worker_gles.h"
#include "impeller/base/validation.h"

namespace impeller::interop {

ReactorWorkerGLES::ReactorWorkerGLES()
    : thread_id_(std::this_thread::get_id()) {}

ReactorWorkerGLES::~ReactorWorkerGLES() = default;

bool ReactorWorkerGLES::CanReactorReactOnCurrentThreadNow(
    const ReactorGLES& reactor) const {
  return thread_id_ == std::this_thread::get_id();
}

bool ReactorWorkerGLES::SetActiveOnCurrentThread(bool active) {
  std::thread::id currentThread = std::this_thread::get_id();
  if(thread_id_.has_value() && thread_id_ != currentThread)
  {
    // Context is active on another thread, this likely indicates and error in user code
    VALIDATION_LOG << "Context is active on a different thread";
    return false;
  }
  thread_id_ = active ? std::optional<std::thread::id>(currentThread) : std::nullopt;
  return true;
}

}  // namespace impeller::interop
