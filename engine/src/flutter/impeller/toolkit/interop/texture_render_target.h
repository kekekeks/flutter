// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FLUTTER_IMPELLER_TOOLKIT_INTEROP_TEXTURE_RENDER_TARGET_H_
#define FLUTTER_IMPELLER_TOOLKIT_INTEROP_TEXTURE_RENDER_TARGET_H_

#include <memory>

#include "impeller/renderer/render_target.h"
#include "impeller/toolkit/interop/context.h"
#include "impeller/toolkit/interop/dl.h"
#include "impeller/toolkit/interop/impeller.h"
#include "impeller/toolkit/interop/object.h"
#include "impeller/toolkit/interop/texture.h"

namespace impeller::interop {

class TextureRenderTarget
    : public Object<TextureRenderTarget,
                    IMPELLER_INTERNAL_HANDLE_NAME(ImpellerTextureRenderTarget)> {
 public:
  explicit TextureRenderTarget(Context& context, const ISize& size);

  ~TextureRenderTarget() override;

  TextureRenderTarget(const TextureRenderTarget&) = delete;

  TextureRenderTarget& operator=(const TextureRenderTarget&) = delete;

  bool IsValid() const;

  bool DrawDisplayList(const DisplayList& dl,
                       std::optional<Rect> cull_rect = std::nullopt);

  ScopedObject<Texture> GetTexture() const;

 private:
  ScopedObject<Context> context_;
  RenderTarget render_target_;
  ScopedObject<Texture> texture_;
  bool is_valid_ = false;
};

}  // namespace impeller::interop

#endif  // FLUTTER_IMPELLER_TOOLKIT_INTEROP_TEXTURE_RENDER_TARGET_H_
