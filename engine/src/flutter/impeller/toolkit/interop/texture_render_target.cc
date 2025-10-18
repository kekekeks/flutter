// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "impeller/toolkit/interop/texture_render_target.h"

#include "impeller/base/validation.h"
#include "impeller/display_list/aiks_context.h"
#include "impeller/display_list/dl_dispatcher.h"
#include "impeller/renderer/render_target.h"

namespace impeller::interop {

TextureRenderTarget::TextureRenderTarget(Context& context, const ISize& size)
    : context_(Ref(&context)) {
  if (!context_ || !context_->IsValid()) {
    return;
  }

  auto impeller_context = context_->GetContext();
  if (!impeller_context) {
    return;
  }

  // Create render target allocator
  RenderTargetAllocator render_target_allocator(
      impeller_context->GetResourceAllocator());

  // Create offscreen render target with color attachment
  render_target_ = render_target_allocator.CreateOffscreen(
      *impeller_context,                                 // context
      size,                                              // size
      /*mip_count=*/1u,                                  // mip_count
      "Texture Render Target",                           // label
      RenderTarget::kDefaultColorAttachmentConfig,       // color_attachment_config
      RenderTarget::kDefaultStencilAttachmentConfig      // stencil_attachment_config
  );

  if (!render_target_.IsValid()) {
    VALIDATION_LOG << "Could not create valid render target.";
    return;
  }

  // Get the color texture from the render target
  auto color_texture = render_target_.GetRenderTargetTexture();
  if (!color_texture || !color_texture->IsValid()) {
    VALIDATION_LOG << "Could not get valid texture from render target.";
    return;
  }

  // Create texture wrapper
  texture_ = Create<Texture>(impeller_context->GetBackendType(), color_texture);

  is_valid_ = texture_ && texture_->IsValid();
}

TextureRenderTarget::~TextureRenderTarget() = default;

bool TextureRenderTarget::IsValid() const {
  return is_valid_;
}

bool TextureRenderTarget::DrawDisplayList(const DisplayList& dl,
                                          std::optional<Rect> cull_rect) {
  if (!IsValid() || !dl.IsValid()) {
    return false;
  }

  auto display_list = dl.GetDisplayList();
  auto& content_context = context_->GetAiksContext().GetContentContext();

  const auto target_cull_rect =
      cull_rect.value_or(Rect::MakeSize(render_target_.GetRenderTargetSize()));

  auto result = RenderToTarget(content_context, render_target_, display_list,
                               target_cull_rect, /*reset_host_buffer=*/true);
  context_->GetContext()->ResetThreadLocalState();
  return result;
}

ScopedObject<Texture> TextureRenderTarget::GetTexture() const {
  if (!IsValid()) {
    return ScopedObject<Texture>{};
  }
  return texture_;
}

}  // namespace impeller::interop
