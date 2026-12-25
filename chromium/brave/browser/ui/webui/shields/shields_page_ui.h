// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PAGE_UI_H_
#define BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PAGE_UI_H_

#include <memory>

#include "brave/browser/ui/webui/shields/shields_ui.mojom.h"
#include "content/public/browser/webui_config.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "ui/webui/mojo_web_ui_controller.h"

class ShieldsPageHandler;
class ShieldsPageUI;

class ShieldsPageUIConfig : public content::DefaultWebUIConfig<ShieldsPageUI> {
 public:
  ShieldsPageUIConfig();
};

// The settings on chrome://shields.
class ShieldsPageUI : public ui::MojoWebUIController,
                      public shields_ui::mojom::PageHandlerFactory {
 public:
  explicit ShieldsPageUI(content::WebUI* web_ui);
  ShieldsPageUI(const ShieldsPageUI&) = delete;
  ShieldsPageUI& operator=(const ShieldsPageUI&) = delete;
  ~ShieldsPageUI() override;

  void BindInterface(
      mojo::PendingReceiver<shields_ui::mojom::PageHandlerFactory> receiver);

 private:
  // shields_ui::mojom::PageHandlerFactory:
  void CreatePageHandler(
      mojo::PendingRemote<shields_ui::mojom::Page> page,
      mojo::PendingReceiver<shields_ui::mojom::PageHandler> receiver) override;

  std::unique_ptr<ShieldsPageHandler> handler_;
  mojo::Receiver<shields_ui::mojom::PageHandlerFactory> factory_receiver_{this};

  WEB_UI_CONTROLLER_TYPE_DECL();
};

#endif  // BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PAGE_UI_H_
