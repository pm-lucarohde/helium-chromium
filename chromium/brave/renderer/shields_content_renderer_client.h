// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_RENDERER_SHIELDS_CONTENT_RENDERER_CLIENT_H_
#define BRAVE_RENDERER_SHIELDS_CONTENT_RENDERER_CLIENT_H_

#include "chrome/renderer/chrome_content_renderer_client.h"

// Adds cosmetic filtering to Chromium's client.
class ShieldsContentRendererClient : public ChromeContentRendererClient {
 public:
  ShieldsContentRendererClient();
  ShieldsContentRendererClient(const ShieldsContentRendererClient&) = delete;
  ShieldsContentRendererClient& operator=(const ShieldsContentRendererClient&) =
      delete;
  ~ShieldsContentRendererClient() override;

  // ChromeContentRendererClient:
  void RenderFrameCreated(content::RenderFrame* render_frame) override;
  void RunScriptsAtDocumentStart(content::RenderFrame* render_frame) override;
};

#endif  // BRAVE_RENDERER_SHIELDS_CONTENT_RENDERER_CLIENT_H_
