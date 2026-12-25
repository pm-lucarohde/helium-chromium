// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PAGE_HANDLER_H_
#define BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PAGE_HANDLER_H_

#include <string>

#include "base/memory/raw_ptr.h"
#include "base/memory/raw_ref.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/values.h"
#include "brave/browser/ui/webui/shields/shields_ui.mojom.h"
#include "brave/components/brave_shields/content/browser/ad_block_subscription_service_manager.h"
#include "brave/components/brave_shields/content/browser/ad_block_subscription_service_manager_observer.h"
#include "components/content_settings/core/browser/content_settings_observer.h"
#include "components/content_settings/core/browser/host_content_settings_map.h"
#include "components/prefs/pref_change_registrar.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/remote.h"

class Profile;

namespace brave_shields {
class BraveShieldsSettingsService;
}  // namespace brave_shields

class ShieldsPageHandler
    : public shields_ui::mojom::PageHandler,
      public brave_shields::AdBlockSubscriptionServiceManagerObserver,
      public content_settings::Observer {
 public:
  ShieldsPageHandler(
      mojo::PendingRemote<shields_ui::mojom::Page> page,
      mojo::PendingReceiver<shields_ui::mojom::PageHandler> receiver,
      Profile* profile);
  ShieldsPageHandler(const ShieldsPageHandler&) = delete;
  ShieldsPageHandler& operator=(const ShieldsPageHandler&) = delete;
  ~ShieldsPageHandler() override;

  // shields_ui::mojom::PageHandler:
  void GetDefaults(GetDefaultsCallback callback) override;
  void SetAdBlockMode(shields_ui::mojom::AdBlockMode mode) override;
  void SetHttpsMode(shields_ui::mojom::HttpsMode mode) override;
  void SetCookieMode(shields_ui::mojom::CookieMode mode) override;
  void SetToggle(shields_ui::mojom::Toggle toggle, bool enabled) override;
  void GetFilterLists(GetFilterListsCallback callback) override;
  void EnableFilterList(const std::string& uuid, bool enabled) override;
  void UpdateFilterLists(UpdateFilterListsCallback callback) override;
  void GetSubscriptions(GetSubscriptionsCallback callback) override;
  void AddSubscription(const std::string& url,
                       AddSubscriptionCallback callback) override;
  void EnableSubscription(const std::string& url, bool enabled) override;
  void RefreshSubscription(const std::string& url) override;
  void RemoveSubscription(const std::string& url) override;
  void GetCustomFilters(GetCustomFiltersCallback callback) override;
  void SetCustomFilters(const std::string& filters,
                        SetCustomFiltersCallback callback) override;
  void GetScriptlets(GetScriptletsCallback callback) override;
  void SaveScriptlet(shields_ui::mojom::ScriptletPtr scriptlet,
                     SaveScriptletCallback callback) override;
  void RemoveScriptlet(const std::string& name,
                       RemoveScriptletCallback callback) override;

 private:
  // brave_shields::AdBlockSubscriptionServiceManagerObserver:
  void OnServiceUpdateEvent() override;

  // content_settings::Observer:
  void OnContentSettingChanged(
      const ContentSettingsPattern& primary_pattern,
      const ContentSettingsPattern& secondary_pattern,
      ContentSettingsTypeSet content_type_set) override;

  bool GetToggle(shields_ui::mojom::Toggle toggle);
  void OnPrefChanged();
  void OnCustomFiltersChanged();

  mojo::Remote<shields_ui::mojom::Page> page_;
  mojo::Receiver<shields_ui::mojom::PageHandler> receiver_;
  const raw_ptr<Profile> profile_;
  const raw_ptr<HostContentSettingsMap> map_;
  const raw_ref<brave_shields::BraveShieldsSettingsService> settings_;
  PrefChangeRegistrar profile_prefs_;
  PrefChangeRegistrar local_state_;
  base::ScopedObservation<brave_shields::AdBlockSubscriptionServiceManager,
                          brave_shields::AdBlockSubscriptionServiceManagerObserver>
      subscriptions_{this};
  base::ScopedObservation<HostContentSettingsMap, content_settings::Observer>
      content_settings_{this};
  base::WeakPtrFactory<ShieldsPageHandler> weak_factory_{this};
};

#endif  // BRAVE_BROWSER_UI_WEBUI_SHIELDS_SHIELDS_PAGE_HANDLER_H_
