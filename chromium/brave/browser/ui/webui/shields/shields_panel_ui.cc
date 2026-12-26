// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/ui/webui/shields/shields_panel_ui.h"

#include <utility>

#include "brave/browser/brave_shields/brave_shields_settings_service_factory.h"
#include "brave/browser/ui/webui/shields/shields_panel_handler.h"
#include "brave/browser/ui/webui/shields/shields_ui_constants.h"
#include "brave/browser/ui/webui/shields/shields_ui_strings.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/webui/favicon_source.h"
#include "chrome/browser/ui/webui/webui_embedding_context.h"
#include "chrome/grit/shields_ui_resources.h"
#include "chrome/grit/shields_ui_resources_map.h"
#include "components/favicon_base/favicon_url_parser.h"
#include "content/public/browser/url_data_source.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/common/url_constants.h"
#include "ui/webui/webui_util.h"

ShieldsPanelUI::ShieldsPanelUI(content::WebUI* web_ui)
    : TopChromeWebUIController(web_ui, /*enable_chrome_send=*/true) {
  Profile* profile = Profile::FromWebUI(web_ui);
  content::WebUIDataSource* source = content::WebUIDataSource::CreateAndAdd(
      profile, shields_ui::kPanelHost);
  shields_ui::AddStrings(source);
  webui::SetupWebUIDataSource(source, kShieldsUiResources,
                              IDR_SHIELDS_UI_PANEL_HTML);
  content::URLDataSource::Add(
      profile, std::make_unique<FaviconSource>(
                   profile, chrome::FaviconUrlFormat::kFavicon2));
}

ShieldsPanelUI::~ShieldsPanelUI() = default;

WEB_UI_CONTROLLER_TYPE_IMPL(ShieldsPanelUI)

void ShieldsPanelUI::BindInterface(
    mojo::PendingReceiver<shields_ui::mojom::PanelHandlerFactory> receiver) {
  factory_receiver_.reset();
  factory_receiver_.Bind(std::move(receiver));
}

void ShieldsPanelUI::CreatePanelHandler(
    mojo::PendingRemote<shields_ui::mojom::Panel> panel,
    mojo::PendingReceiver<shields_ui::mojom::PanelHandler> receiver) {
  BrowserWindowInterface* browser =
      webui::GetBrowserWindowInterface(web_ui()->GetWebContents());
  auto* settings = BraveShieldsSettingsServiceFactory::GetForProfile(
      Profile::FromWebUI(web_ui()));
  // Without a window there is no active tab, for example if the address is
  // opened in a tab.
  if (browser && settings) {
    handler_ = std::make_unique<ShieldsPanelHandler>(
        std::move(panel), std::move(receiver), this, browser, *settings);
  }
}

ShieldsPanelUIConfig::ShieldsPanelUIConfig()
    : DefaultTopChromeWebUIConfig(content::kChromeUIScheme,
                                  shields_ui::kPanelHost) {}

bool ShieldsPanelUIConfig::ShouldAutoResizeHost() {
  return true;
}
