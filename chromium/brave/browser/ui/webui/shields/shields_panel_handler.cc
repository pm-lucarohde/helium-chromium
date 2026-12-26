// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/ui/webui/shields/shields_panel_handler.h"

#include <array>
#include <optional>
#include <utility>

#include "brave/browser/brave_browser_process.h"
#include "brave/browser/ui/webui/shields/shields_ui_constants.h"
#include "brave/browser/ui/webui/shields/shields_ui_modes.h"
#include "brave/components/brave_shields/content/browser/ad_block_service.h"
#include "brave/components/brave_shields/core/browser/brave_shields_settings_service.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/singleton_tabs.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/webui/top_chrome/top_chrome_web_ui_controller.h"
#include "components/content_settings/core/common/content_settings_types.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/base_window.h"
#include "ui/gfx/geometry/rect.h"
#include "url/gurl.h"

namespace {

using brave_shields::BraveShieldsTabHelper;

constexpr char kLearnMoreURL[] = "https://brave.com/privacy-features/";

struct FingerprintFeature {
  ContentSettingsType type;
  const char* name;
};

// Names of web features, which are the same in every language.
constexpr auto kFingerprintFeatures = std::to_array<FingerprintFeature>({
    {ContentSettingsType::BRAVE_WEBCOMPAT_AUDIO, "Web Audio"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_CANVAS, "Canvas"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_DEVICE_MEMORY, "Device Memory"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_EVENT_SOURCE_POOL, "EventSource"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_FONT, "Fonts"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_HARDWARE_CONCURRENCY,
     "Hardware Concurrency"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_KEYBOARD, "Keyboard Map"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_LANGUAGE, "Accept-Language"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_MEDIA_DEVICES, "Media Devices"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_PLUGINS, "Plugins"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_SCREEN, "Screen"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_SPEECH_SYNTHESIS,
     "Speech Synthesis"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_USB_DEVICE_SERIAL_NUMBER, "WebUSB"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_USER_AGENT, "User-Agent"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_WEBGL, "WebGL"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_WEBGL2, "WebGL 2"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_WEBGPU, "WebGPU"},
    {ContentSettingsType::BRAVE_WEBCOMPAT_WEB_SOCKETS_POOL, "WebSocket"},
});

std::vector<std::string> ToStrings(const std::vector<GURL>& urls) {
  std::vector<std::string> strings;
  strings.reserve(urls.size());
  for (const GURL& url : urls) {
    strings.push_back(url.spec());
  }
  return strings;
}

}  // namespace

ShieldsPanelHandler::ShieldsPanelHandler(
    mojo::PendingRemote<shields_ui::mojom::Panel> panel,
    mojo::PendingReceiver<shields_ui::mojom::PanelHandler> receiver,
    TopChromeWebUIController* controller,
    BrowserWindowInterface* browser,
    brave_shields::BraveShieldsSettingsService& settings)
    : panel_(std::move(panel)),
      receiver_(this, std::move(receiver)),
      controller_(controller),
      browser_(browser),
      settings_(settings) {
  TabStripModel* tab_strip_model = browser_->GetTabStripModel();
  tab_strip_model->AddObserver(this);
  ObserveTab(tab_strip_model->GetActiveTab());
}

ShieldsPanelHandler::~ShieldsPanelHandler() {
  ObserveTab(nullptr);
}

void ShieldsPanelHandler::ShowUI() {
  if (auto embedder = controller_->embedder()) {
    embedder->ShowUI();
  }
}

void ShieldsPanelHandler::CloseUI() {
  if (auto embedder = controller_->embedder()) {
    embedder->CloseUI();
  }
}

void ShieldsPanelHandler::GetSite(GetSiteCallback callback) {
  if (!tab_helper_ ||
      !tab_helper_->GetCurrentSiteURL().SchemeIsHTTPOrHTTPS()) {
    std::move(callback).Run(nullptr);
    return;
  }

  const GURL url = tab_helper_->GetCurrentSiteURL();
  auto site = shields_ui::mojom::Site::New();
  site->host = url.host();
  site->url = url.GetWithoutFilename().spec();
  site->window_height = browser_->GetWindow()->GetBounds().height();
  site->enabled = settings_->IsBraveShieldsEnabled(url);
  site->managed = settings_->IsBraveShieldsManaged(url);
  site->blocked_count = tab_helper_->GetTotalBlockedCount();
  site->blocked_requests = ToStrings(tab_helper_->GetBlockedAdsList());
  site->blocked_scripts = ToStrings(tab_helper_->GetBlockedJsList());
  site->allowed_scripts = ToStrings(tab_helper_->GetAllowedJsList());
  site->ad_block_mode = static_cast<shields_ui::mojom::AdBlockMode>(
      settings_->GetAdBlockMode(url));
  site->https_mode = static_cast<shields_ui::mojom::HttpsMode>(
      tab_helper_->GetHttpsUpgradeMode());
  site->cookie_mode = static_cast<shields_ui::mojom::CookieMode>(
      tab_helper_->GetCookieBlockMode());
  site->block_fingerprinting =
      settings_->GetFingerprintMode(url) !=
      brave_shields::mojom::FingerprintMode::ALLOW_MODE;
  site->block_scripts = settings_->IsNoScriptEnabled(url);
  site->scripts_overridden =
      !!settings_->GetJsContentSettingOverriddenData(url);
  site->forget_on_close = settings_->GetForgetFirstPartyStorageEnabled(url);
  site->has_blocked_elements =
      g_brave_browser_process->ad_block_service()->AreAnyBlockedElementsPresent(
          url.host());

  const auto& used = tab_helper_->GetInvokedWebcompatFeatures();
  const auto allowed = tab_helper_->GetWebcompatSettings();
  for (const auto& feature : kFingerprintFeatures) {
    const auto setting = allowed.find(feature.type);
    const bool is_allowed = setting != allowed.end() && setting->second;
    if (is_allowed || used.contains(feature.type)) {
      site->fingerprint_exceptions.push_back(
          shields_ui::mojom::FingerprintException::New(
              static_cast<int32_t>(feature.type), feature.name, is_allowed));
    }
  }

  std::move(callback).Run(std::move(site));
}

void ShieldsPanelHandler::SetEnabled(bool enabled) {
  if (tab_helper_) {
    tab_helper_->SetBraveShieldsEnabled(enabled);
  }
}

void ShieldsPanelHandler::SetAdBlockMode(shields_ui::mojom::AdBlockMode mode) {
  if (tab_helper_) {
    settings_->SetAdBlockMode(
        static_cast<brave_shields::mojom::AdBlockMode>(mode),
        tab_helper_->GetCurrentSiteURL());
    tab_helper_->ReloadWebContents();
  }
}

void ShieldsPanelHandler::SetHttpsMode(shields_ui::mojom::HttpsMode mode) {
  if (tab_helper_) {
    tab_helper_->SetHttpsUpgradeMode(
        static_cast<brave_shields::mojom::HttpsUpgradeMode>(mode));
  }
}

void ShieldsPanelHandler::SetCookieMode(shields_ui::mojom::CookieMode mode) {
  if (tab_helper_) {
    tab_helper_->SetCookieBlockMode(
        static_cast<brave_shields::mojom::CookieBlockMode>(mode));
  }
}

void ShieldsPanelHandler::SetBlockFingerprinting(bool block) {
  if (tab_helper_) {
    settings_->SetFingerprintMode(
        block ? brave_shields::mojom::FingerprintMode::STANDARD_MODE
              : brave_shields::mojom::FingerprintMode::ALLOW_MODE,
        tab_helper_->GetCurrentSiteURL());
    tab_helper_->ReloadWebContents();
  }
}

void ShieldsPanelHandler::SetBlockScripts(bool block) {
  if (tab_helper_) {
    settings_->SetNoScriptEnabled(block, tab_helper_->GetCurrentSiteURL());
    tab_helper_->ReloadWebContents();
  }
}

void ShieldsPanelHandler::SetForgetOnClose(bool forget) {
  if (tab_helper_) {
    settings_->SetForgetFirstPartyStorageEnabled(
        forget, tab_helper_->GetCurrentSiteURL());
  }
}

void ShieldsPanelHandler::SetFingerprintException(int32_t type, bool allowed) {
  if (!tab_helper_) {
    return;
  }
  // The page must not be able to change any other setting.
  for (const auto& feature : kFingerprintFeatures) {
    if (static_cast<int32_t>(feature.type) == type) {
      tab_helper_->SetWebcompatEnabled(feature.type, allowed);
      return;
    }
  }
}

void ShieldsPanelHandler::AllowScriptsOnce(
    const std::vector<std::string>& scripts) {
  if (tab_helper_) {
    tab_helper_->AllowScriptsOnce(scripts);
  }
}

void ShieldsPanelHandler::BlockScripts(
    const std::vector<std::string>& scripts) {
  if (tab_helper_) {
    tab_helper_->BlockAllowedScripts(scripts);
  }
}

void ShieldsPanelHandler::ShowBlockedElements() {
  if (!tab_helper_) {
    return;
  }
  g_brave_browser_process->ad_block_service()->ResetCosmeticFilter(
      tab_helper_->GetCurrentSiteURL().host());
  tab_helper_->ReloadWebContents();
}

void ShieldsPanelHandler::OpenSettings() {
  OpenTab(shields_ui::kPageURL);
}

void ShieldsPanelHandler::OpenFilterLists() {
  OpenTab(shields_ui::kFiltersURL);
}

void ShieldsPanelHandler::OpenLearnMore() {
  OpenTab(kLearnMoreURL);
}

void ShieldsPanelHandler::OpenTab(std::string_view url) {
  ShowSingletonTab(browser_, GURL(url));
  CloseUI();
}

void ShieldsPanelHandler::OnResourcesChanged() {
  panel_->OnSiteChanged();
}

void ShieldsPanelHandler::OnShieldsEnabledChanged() {
  panel_->OnSiteChanged();
}

void ShieldsPanelHandler::OnTabStripModelChanged(
    TabStripModel* tab_strip_model,
    const TabStripModelChange& change,
    const TabStripSelectionChange& selection) {
  if (selection.active_tab_changed()) {
    ObserveTab(selection.new_tab);
    panel_->OnSiteChanged();
  }
}

void ShieldsPanelHandler::ObserveTab(tabs::TabInterface* tab) {
  if (tab_helper_) {
    tab_helper_->RemoveObserver(this);
  }
  tab_helper_ = nullptr;
  if (auto* tab_helper = BraveShieldsTabHelper::From(tab)) {
    tab_helper_ = tab_helper->GetWeakPtr();
    tab_helper_->AddObserver(this);
  }
}
