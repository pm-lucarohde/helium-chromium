// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/ui/webui/shields/shields_page_ui.h"

#include <utility>

#include "brave/browser/ui/webui/shields/shields_page_handler.h"
#include "brave/browser/ui/webui/shields/shields_ui_constants.h"
#include "brave/browser/ui/webui/shields/shields_ui_strings.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/webui/theme_source.h"
#include "chrome/grit/shields_ui_resources.h"
#include "chrome/grit/shields_ui_resources_map.h"
#include "content/public/browser/url_data_source.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/common/url_constants.h"
#include "ui/webui/webui_util.h"

ShieldsPageUIConfig::ShieldsPageUIConfig()
    : DefaultWebUIConfig(content::kChromeUIScheme, shields_ui::kPageHost) {}

ShieldsPageUI::ShieldsPageUI(content::WebUI* web_ui)
    : ui::MojoWebUIController(web_ui, /*enable_chrome_send=*/false) {
  Profile* profile = Profile::FromWebUI(web_ui);
  content::WebUIDataSource* source =
      content::WebUIDataSource::CreateAndAdd(profile, shields_ui::kPageHost);
  shields_ui::AddStrings(source);
  webui::SetupWebUIDataSource(source, kShieldsUiResources,
                              IDR_SHIELDS_UI_PAGE_HTML);
  content::URLDataSource::Add(profile, std::make_unique<ThemeSource>(profile));
}

ShieldsPageUI::~ShieldsPageUI() = default;

WEB_UI_CONTROLLER_TYPE_IMPL(ShieldsPageUI)

void ShieldsPageUI::BindInterface(
    mojo::PendingReceiver<shields_ui::mojom::PageHandlerFactory> receiver) {
  factory_receiver_.reset();
  factory_receiver_.Bind(std::move(receiver));
}

void ShieldsPageUI::CreatePageHandler(
    mojo::PendingRemote<shields_ui::mojom::Page> page,
    mojo::PendingReceiver<shields_ui::mojom::PageHandler> receiver) {
  handler_ = std::make_unique<ShieldsPageHandler>(
      std::move(page), std::move(receiver), Profile::FromWebUI(web_ui()));
}
