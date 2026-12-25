// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PANEL_UI_H_
#define BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PANEL_UI_H_

#include <memory>
#include <string_view>

#include "brave/browser/ui/webui/shields/shields_ui.mojom.h"
#include "chrome/browser/ui/webui/top_chrome/top_chrome_web_ui_controller.h"
#include "chrome/browser/ui/webui/top_chrome/top_chrome_webui_config.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/receiver.h"

class ShieldsPanelHandler;

// The bubble below the Shields button.
class ShieldsPanelUI : public TopChromeWebUIController,
                       public shields_ui::mojom::PanelHandlerFactory {
 public:
  explicit ShieldsPanelUI(content::WebUI* web_ui);
  ShieldsPanelUI(const ShieldsPanelUI&) = delete;
  ShieldsPanelUI& operator=(const ShieldsPanelUI&) = delete;
  ~ShieldsPanelUI() override;

  void BindInterface(
      mojo::PendingReceiver<shields_ui::mojom::PanelHandlerFactory> receiver);

  static constexpr std::string_view GetWebUIName() { return "ShieldsPanel"; }

 private:
  // shields_ui::mojom::PanelHandlerFactory:
  void CreatePanelHandler(
      mojo::PendingRemote<shields_ui::mojom::Panel> panel,
      mojo::PendingReceiver<shields_ui::mojom::PanelHandler> receiver) override;

  std::unique_ptr<ShieldsPanelHandler> handler_;
  mojo::Receiver<shields_ui::mojom::PanelHandlerFactory> factory_receiver_{
      this};

  WEB_UI_CONTROLLER_TYPE_DECL();
};

class ShieldsPanelUIConfig
    : public DefaultTopChromeWebUIConfig<ShieldsPanelUI> {
 public:
  ShieldsPanelUIConfig();

  // DefaultTopChromeWebUIConfig:
  bool ShouldAutoResizeHost() override;
};

#endif  // BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PANEL_UI_H_
