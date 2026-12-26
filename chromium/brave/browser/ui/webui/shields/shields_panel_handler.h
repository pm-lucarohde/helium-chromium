// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PANEL_HANDLER_H_
#define BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PANEL_HANDLER_H_

#include <string>
#include <string_view>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "base/memory/raw_ref.h"
#include "base/memory/weak_ptr.h"
#include "brave/browser/brave_shields/brave_shields_tab_helper.h"
#include "brave/browser/ui/webui/shields/shields_ui.mojom.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/remote.h"

class BrowserWindowInterface;
class TopChromeWebUIController;

namespace brave_shields {
class BraveShieldsSettingsService;
}  // namespace brave_shields

// Shows and changes the settings for the page in the active tab.
class ShieldsPanelHandler : public shields_ui::mojom::PanelHandler,
                            public brave_shields::BraveShieldsTabHelper::Observer,
                            public TabStripModelObserver {
 public:
  ShieldsPanelHandler(
      mojo::PendingRemote<shields_ui::mojom::Panel> panel,
      mojo::PendingReceiver<shields_ui::mojom::PanelHandler> receiver,
      TopChromeWebUIController* controller,
      BrowserWindowInterface* browser,
      brave_shields::BraveShieldsSettingsService& settings);
  ShieldsPanelHandler(const ShieldsPanelHandler&) = delete;
  ShieldsPanelHandler& operator=(const ShieldsPanelHandler&) = delete;
  ~ShieldsPanelHandler() override;

  // shields_ui::mojom::PanelHandler:
  void ShowUI() override;
  void GetSite(GetSiteCallback callback) override;
  void SetEnabled(bool enabled) override;
  void SetAdBlockMode(shields_ui::mojom::AdBlockMode mode) override;
  void SetHttpsMode(shields_ui::mojom::HttpsMode mode) override;
  void SetCookieMode(shields_ui::mojom::CookieMode mode) override;
  void SetBlockFingerprinting(bool block) override;
  void SetBlockScripts(bool block) override;
  void SetForgetOnClose(bool forget) override;
  void SetFingerprintException(int32_t type, bool allowed) override;
  void AllowScriptsOnce(const std::vector<std::string>& scripts) override;
  void BlockScripts(const std::vector<std::string>& scripts) override;
  void ShowBlockedElements() override;
  void OpenSettings() override;
  void OpenFilterLists() override;
  void OpenLearnMore() override;

 private:
  // brave_shields::BraveShieldsTabHelper::Observer:
  void OnResourcesChanged() override;
  void OnShieldsEnabledChanged() override;

  // TabStripModelObserver:
  void OnTabStripModelChanged(
      TabStripModel* tab_strip_model,
      const TabStripModelChange& change,
      const TabStripSelectionChange& selection) override;

  void ObserveTab(tabs::TabInterface* tab);
  void OpenTab(std::string_view url);
  void CloseUI();

  mojo::Remote<shields_ui::mojom::Panel> panel_;
  mojo::Receiver<shields_ui::mojom::PanelHandler> receiver_;
  const raw_ptr<TopChromeWebUIController> controller_;
  const raw_ptr<BrowserWindowInterface> browser_;
  const raw_ref<brave_shields::BraveShieldsSettingsService> settings_;
  // Null if the tab has no page yet or is closed.
  base::WeakPtr<brave_shields::BraveShieldsTabHelper> tab_helper_;
};

#endif  // BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PANEL_HANDLER_H_
