// Copyright (c) 2025 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/browser/brave_shields/brave_shields_settings_service_factory.h"

#include "base/no_destructor.h"
#include "brave/browser/brave_shields/brave_shields_web_contents_observer.h"
#include "brave/components/brave_shields/content/browser/ad_block_pref_service.h"
#include "brave/components/brave_shields/core/browser/brave_shields_p3a.h"
#include "brave/components/brave_shields/core/browser/brave_shields_settings_service.h"
#include "brave/components/brave_shields/core/common/pref_names.h"
#include "brave/components/constants/pref_names.h"
#include "chrome/browser/browser_process.h"
#include "brave/components/de_amp/common/pref_names.h"
#include "brave/components/debounce/core/browser/debounce_service.h"
#include "brave/components/query_filter/common/pref_names.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_selections.h"
#include "components/pref_registry/pref_registry_syncable.h"
#include "content/public/browser/browser_context.h"

// static
BraveShieldsSettingsServiceFactory*
BraveShieldsSettingsServiceFactory::GetInstance() {
  static base::NoDestructor<BraveShieldsSettingsServiceFactory> instance;
  return instance.get();
}

// static
brave_shields::BraveShieldsSettingsService*
BraveShieldsSettingsServiceFactory::GetForProfile(Profile* profile) {
  return static_cast<brave_shields::BraveShieldsSettingsService*>(
      GetInstance()->GetServiceForBrowserContext(profile, true));
}

BraveShieldsSettingsServiceFactory::BraveShieldsSettingsServiceFactory()
    : ProfileKeyedServiceFactory(
          "BraveShieldsSettingsService",
          ProfileSelections::Builder()
              // this should match HostContentSettingsMapFactory
              .WithRegular(ProfileSelection::kOwnInstance)
              .WithGuest(ProfileSelection::kOwnInstance)
              .Build()) {
  DependsOn(HostContentSettingsMapFactory::GetInstance());
}

BraveShieldsSettingsServiceFactory::~BraveShieldsSettingsServiceFactory() =
    default;

std::unique_ptr<KeyedService>
BraveShieldsSettingsServiceFactory::BuildServiceInstanceForBrowserContext(
    content::BrowserContext* context) const {
  auto* profile = Profile::FromBrowserContext(context);
  auto* map = HostContentSettingsMapFactory::GetForProfile(profile);
  CHECK(map);
  return std::make_unique<brave_shields::BraveShieldsSettingsService>(
      *map, g_browser_process->local_state(), profile->GetPrefs());
}

// Registers the preferences of all Shields code, in place of brave-core's
// brave_profile_prefs.cc.
void BraveShieldsSettingsServiceFactory::RegisterProfilePrefs(
    user_prefs::PrefRegistrySyncable* registry) {
  brave_shields::BraveShieldsSettingsService::RegisterProfilePrefs(registry);
  brave_shields::BraveShieldsWebContentsObserver::RegisterProfilePrefs(
      registry);
  brave_shields::RegisterShieldsP3AProfilePrefs(registry);
  brave_shields::RegisterShieldsP3AProfilePrefsForMigration(registry);
  brave_shields::AdBlockPrefService::RegisterProfilePrefsForMigration(registry);
  registry->RegisterBooleanPref(kAdControlType, true);
  registry->RegisterBooleanPref(kShieldsAdvancedViewEnabled, false);
  registry->RegisterBooleanPref(kShieldsStatsBadgeVisible, true);
  registry->RegisterBooleanPref(brave_shields::prefs::kAdBlockDeveloperMode,
                                false);
  registry->RegisterIntegerPref(brave_shields::prefs::kShieldsDisabledCount, 0);
  registry->RegisterBooleanPref(
      brave_shields::prefs::kAdBlockOnlyModePromptDismissed, false);
  registry->RegisterBooleanPref(
      brave_shields::prefs::kShredBrowsingHistoryEnabled, false);
  registry->RegisterBooleanPref(
      query_filter::kTrackingQueryParametersFilteringEnabled, true);
  de_amp::RegisterProfilePrefs(registry);
  debounce::DebounceService::RegisterProfilePrefs(registry);
}
