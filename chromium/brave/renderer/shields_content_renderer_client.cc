// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/renderer/shields_content_renderer_client.h"

#include "base/feature_list.h"
#include "base/functional/bind.h"
#include "brave/components/brave_shields/core/common/features.h"
#include "brave/components/cosmetic_filters/renderer/cosmetic_filters_js_render_frame_observer.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "chrome/renderer/chrome_render_thread_observer.h"

ShieldsContentRendererClient::ShieldsContentRendererClient() = default;
ShieldsContentRendererClient::~ShieldsContentRendererClient() = default;

void ShieldsContentRendererClient::RenderFrameCreated(
    content::RenderFrame* render_frame) {
  ChromeContentRendererClient::RenderFrameCreated(render_frame);

  if (base::FeatureList::IsEnabled(
          brave_shields::features::kBraveAdblockCosmeticFiltering)) {
    // Deletes itself together with the frame. The client lives as long as the
    // process.
    new cosmetic_filters::CosmeticFiltersJsRenderFrameObserver(
        render_frame, ISOLATED_WORLD_ID_SHIELDS,
        base::BindRepeating(
            [](ShieldsContentRendererClient* client) {
              return client->GetChromeObserver()
                  ->GetDynamicParams()
                  ->de_amp_enabled;
            },
            base::Unretained(this)));
  }
}

void ShieldsContentRendererClient::RunScriptsAtDocumentStart(
    content::RenderFrame* render_frame) {
  // Before the scripts of any extension.
  if (auto* observer =
          cosmetic_filters::CosmeticFiltersJsRenderFrameObserver::Get(
              render_frame)) {
    observer->RunScriptsAtDocumentStart();
  }
  ChromeContentRendererClient::RunScriptsAtDocumentStart(render_frame);
}
