// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/ui/webui/shields/shields_page_handler.h"

#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "base/base64.h"
#include "base/check_deref.h"
#include "base/functional/bind.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "brave/browser/brave_browser_process.h"
#include "brave/browser/brave_shields/brave_shields_settings_service_factory.h"
#include "brave/browser/ui/webui/shields/shields_ui_modes.h"
#include "brave/components/brave_shields/content/browser/ad_block_custom_filters_provider.h"
#include "brave/components/brave_shields/content/browser/ad_block_service.h"
#include "brave/components/brave_shields/core/browser/ad_block_component_service_manager.h"
#include "brave/components/brave_shields/core/browser/ad_block_custom_resource_provider.h"
#include "brave/components/brave_shields/core/browser/brave_shields_settings_service.h"
#include "brave/components/brave_shields/core/browser/brave_shields_utils.h"
#include "brave/components/brave_shields/core/common/pref_names.h"
#include "brave/components/constants/pref_names.h"
#include "brave/components/de_amp/common/pref_names.h"
#include "brave/components/debounce/core/common/pref_names.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/content_settings/cookie_settings_factory.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/content_settings/core/browser/cookie_settings.h"
#include "components/prefs/pref_service.h"
#include "mojo/public/cpp/bindings/callback_helpers.h"
#include "ui/base/l10n/time_format.h"
#include "url/gurl.h"

namespace {

using brave_shields::ControlType;
using shields_ui::mojom::Toggle;

constexpr char kScriptletType[] = "application/javascript";

struct TogglePref {
  const char* name;
  // Otherwise it belongs to the profile.
  bool local_state;
};

// Returns nothing for the ones that are content settings.
std::optional<TogglePref> GetPref(Toggle toggle) {
  switch (toggle) {
    case Toggle::kBlockFingerprinting:
    case Toggle::kBlockScripts:
    case Toggle::kForgetOnClose:
      return std::nullopt;
    case Toggle::kReduceLanguage:
      return TogglePref(brave_shields::prefs::kReduceLanguageEnabled, false);
    case Toggle::kDeAmp:
      return TogglePref(de_amp::kDeAmpPrefEnabled, false);
    case Toggle::kSkipBouncePages:
      return TogglePref(debounce::prefs::kDebounceEnabled, false);
    case Toggle::kShowCount:
      return TogglePref(kShieldsStatsBadgeVisible, false);
    case Toggle::kFacebookEmbeds:
      return TogglePref(brave_shields::prefs::kFBEmbedControlType, true);
    case Toggle::kTwitterEmbeds:
      return TogglePref(brave_shields::prefs::kTwitterEmbedControlType, true);
    case Toggle::kLinkedInEmbeds:
      return TogglePref(brave_shields::prefs::kLinkedInEmbedControlType, true);
    case Toggle::kPickElementInPrivate:
      return TogglePref(brave_shields::prefs::kAllowElementBlockerInPrivateMode,
                        true);
    case Toggle::kDeveloperMode:
      return TogglePref(brave_shields::prefs::kAdBlockDeveloperMode, false);
  }
}

brave_shields::AdBlockService& AdBlock() {
  return *g_brave_browser_process->ad_block_service();
}

using ScriptletStatus = brave_shields::AdBlockCustomResourceProvider::ErrorCode;

base::OnceCallback<void(ScriptletStatus)> ToBool(
    base::OnceCallback<void(bool)> callback) {
  return base::BindOnce(
      [](base::OnceCallback<void(bool)> callback, ScriptletStatus status) {
        std::move(callback).Run(status == ScriptletStatus::kOk);
      },
      std::move(callback));
}

}  // namespace

ShieldsPageHandler::ShieldsPageHandler(
    mojo::PendingRemote<shields_ui::mojom::Page> page,
    mojo::PendingReceiver<shields_ui::mojom::PageHandler> receiver,
    Profile* profile)
    : page_(std::move(page)),
      receiver_(this, std::move(receiver)),
      profile_(profile),
      map_(HostContentSettingsMapFactory::GetForProfile(profile)),
      settings_(CHECK_DEREF(
          BraveShieldsSettingsServiceFactory::GetForProfile(profile))) {
  profile_prefs_.Init(profile->GetPrefs());
  local_state_.Init(g_browser_process->local_state());
  for (int i = 0; i <= static_cast<int>(Toggle::kMaxValue); ++i) {
    if (const auto pref = GetPref(static_cast<Toggle>(i))) {
      (pref->local_state ? local_state_ : profile_prefs_)
          .Add(pref->name,
               base::BindRepeating(&ShieldsPageHandler::OnPrefChanged,
                                   base::Unretained(this)));
    }
  }
  local_state_.Add(
      brave_shields::prefs::kAdBlockCustomFilters,
      base::BindRepeating(&ShieldsPageHandler::OnCustomFiltersChanged,
                          base::Unretained(this)));
  subscriptions_.Observe(AdBlock().subscription_service_manager());
  content_settings_.Observe(map_.get());
}

ShieldsPageHandler::~ShieldsPageHandler() = default;

void ShieldsPageHandler::GetDefaults(GetDefaultsCallback callback) {
  auto defaults = shields_ui::mojom::Defaults::New();
  defaults->ad_block_mode = static_cast<shields_ui::mojom::AdBlockMode>(
      settings_->GetDefaultAdBlockMode());
  switch (brave_shields::GetHttpsUpgradeControlType(map_, GURL())) {
    case ControlType::BLOCK:
      defaults->https_mode = shields_ui::mojom::HttpsMode::kStrict;
      break;
    case ControlType::ALLOW:
      defaults->https_mode = shields_ui::mojom::HttpsMode::kDisabled;
      break;
    default:
      defaults->https_mode = shields_ui::mojom::HttpsMode::kStandard;
      break;
  }
  switch (brave_shields::GetCookieControlType(
      map_, CookieSettingsFactory::GetForProfile(profile_).get(), GURL())) {
    case ControlType::BLOCK:
      defaults->cookie_mode = shields_ui::mojom::CookieMode::kBlockAll;
      break;
    case ControlType::ALLOW:
      defaults->cookie_mode = shields_ui::mojom::CookieMode::kAllow;
      break;
    default:
      defaults->cookie_mode = shields_ui::mojom::CookieMode::kBlockCrossSite;
      break;
  }
  for (int i = 0; i <= static_cast<int>(Toggle::kMaxValue); ++i) {
    const auto toggle = static_cast<Toggle>(i);
    defaults->toggles.push_back(
        shields_ui::mojom::ToggleState::New(toggle, GetToggle(toggle)));
  }
  std::move(callback).Run(std::move(defaults));
}

void ShieldsPageHandler::SetAdBlockMode(shields_ui::mojom::AdBlockMode mode) {
  settings_->SetDefaultAdBlockMode(
      static_cast<brave_shields::mojom::AdBlockMode>(mode));
}

void ShieldsPageHandler::SetHttpsMode(shields_ui::mojom::HttpsMode mode) {
  ControlType type = ControlType::BLOCK_THIRD_PARTY;
  if (mode == shields_ui::mojom::HttpsMode::kStrict) {
    type = ControlType::BLOCK;
  } else if (mode == shields_ui::mojom::HttpsMode::kDisabled) {
    type = ControlType::ALLOW;
  }
  brave_shields::SetHttpsUpgradeControlType(map_, type, GURL(),
                                            g_browser_process->local_state());
}

void ShieldsPageHandler::SetCookieMode(shields_ui::mojom::CookieMode mode) {
  ControlType type = ControlType::BLOCK_THIRD_PARTY;
  if (mode == shields_ui::mojom::CookieMode::kBlockAll) {
    type = ControlType::BLOCK;
  } else if (mode == shields_ui::mojom::CookieMode::kAllow) {
    type = ControlType::ALLOW;
  }
  brave_shields::SetCookieControlType(map_, profile_->GetPrefs(), type, GURL(),
                                      g_browser_process->local_state());
  // The third-party setting is a pref, which isn't observed here.
  page_->OnDefaultsChanged();
}

bool ShieldsPageHandler::GetToggle(Toggle toggle) {
  if (const auto pref = GetPref(toggle)) {
    return (pref->local_state ? local_state_ : profile_prefs_)
        .prefs()
        ->GetBoolean(pref->name);
  }
  switch (toggle) {
    case Toggle::kBlockFingerprinting:
      return settings_->GetDefaultFingerprintMode() !=
             brave_shields::mojom::FingerprintMode::ALLOW_MODE;
    case Toggle::kBlockScripts:
      return settings_->IsNoScriptEnabledByDefault();
    case Toggle::kForgetOnClose:
      return settings_->GetForgetFirstPartyStorageEnabled(GURL());
    default:
      return false;
  }
}

void ShieldsPageHandler::SetToggle(Toggle toggle, bool enabled) {
  if (const auto pref = GetPref(toggle)) {
    (pref->local_state ? local_state_ : profile_prefs_)
        .prefs()
        ->SetBoolean(pref->name, enabled);
    return;
  }
  switch (toggle) {
    case Toggle::kBlockFingerprinting:
      settings_->SetDefaultFingerprintMode(
          enabled ? brave_shields::mojom::FingerprintMode::STANDARD_MODE
                  : brave_shields::mojom::FingerprintMode::ALLOW_MODE);
      break;
    case Toggle::kBlockScripts:
      settings_->SetNoScriptEnabledByDefault(enabled);
      break;
    case Toggle::kForgetOnClose:
      settings_->SetForgetFirstPartyStorageEnabled(enabled, GURL());
      break;
    default:
      break;
  }
}

void ShieldsPageHandler::GetFilterLists(GetFilterListsCallback callback) {
  std::vector<shields_ui::mojom::FilterListPtr> lists;
  for (const base::Value& entry :
       AdBlock().component_service_manager()->GetRegionalLists()) {
    const base::DictValue& dict = entry.GetDict();
    auto text = [&](std::string_view key) {
      const std::string* value = dict.FindString(key);
      return value ? *value : std::string();
    };
    lists.push_back(shields_ui::mojom::FilterList::New(
        text("uuid"), text("title"), text("desc"), text("support_url"),
        dict.FindBool("enabled").value_or(false)));
  }
  std::move(callback).Run(std::move(lists));
}

void ShieldsPageHandler::EnableFilterList(const std::string& uuid,
                                          bool enabled) {
  AdBlock().component_service_manager()->EnableFilterList(uuid, enabled);
}

void ShieldsPageHandler::UpdateFilterLists(UpdateFilterListsCallback callback) {
  AdBlock().component_service_manager()->UpdateFilterLists(
      mojo::WrapCallbackWithDefaultInvokeIfNotRun(std::move(callback), false));
}

void ShieldsPageHandler::GetSubscriptions(GetSubscriptionsCallback callback) {
  std::vector<shields_ui::mojom::SubscriptionPtr> subscriptions;
  for (const auto& info :
       AdBlock().subscription_service_manager()->GetSubscriptions()) {
    auto subscription = shields_ui::mojom::Subscription::New();
    subscription->url = info.subscription_url.spec();
    subscription->title =
        info.title && !info.title->empty() ? *info.title : subscription->url;
    subscription->enabled = info.enabled;
    if (!info.last_successful_update_attempt.is_min()) {
      subscription->last_update = base::UTF16ToUTF8(ui::TimeFormat::Simple(
          ui::TimeFormat::FORMAT_ELAPSED, ui::TimeFormat::LENGTH_LONG,
          base::Time::Now() - info.last_successful_update_attempt));
    }
    subscription->failed =
        info.last_update_attempt != info.last_successful_update_attempt;
    subscriptions.push_back(std::move(subscription));
  }
  std::move(callback).Run(std::move(subscriptions));
}

void ShieldsPageHandler::AddSubscription(const std::string& url,
                                         AddSubscriptionCallback callback) {
  const GURL subscription_url(url);
  const bool valid = subscription_url.SchemeIs(url::kHttpsScheme);
  if (valid) {
    AdBlock().subscription_service_manager()->CreateSubscription(
        subscription_url);
    page_->OnSubscriptionsChanged();
  }
  std::move(callback).Run(valid);
}

void ShieldsPageHandler::EnableSubscription(const std::string& url,
                                            bool enabled) {
  AdBlock().subscription_service_manager()->EnableSubscription(GURL(url),
                                                               enabled);
}

void ShieldsPageHandler::RefreshSubscription(const std::string& url) {
  AdBlock().subscription_service_manager()->RefreshSubscription(
      GURL(url), /*from_ui=*/true);
}

void ShieldsPageHandler::RemoveSubscription(const std::string& url) {
  AdBlock().subscription_service_manager()->DeleteSubscription(GURL(url));
  page_->OnSubscriptionsChanged();
}

void ShieldsPageHandler::GetCustomFilters(GetCustomFiltersCallback callback) {
  std::move(callback).Run(
      AdBlock().custom_filters_provider()->GetCustomFilters());
}

void ShieldsPageHandler::SetCustomFilters(const std::string& filters,
                                          SetCustomFiltersCallback callback) {
  std::move(callback).Run(
      AdBlock().custom_filters_provider()->UpdateCustomFilters(filters));
}

void ShieldsPageHandler::GetScriptlets(GetScriptletsCallback callback) {
  AdBlock().custom_resource_provider()->GetCustomResources(base::BindOnce(
      [](GetScriptletsCallback callback, base::Value resources) {
        std::vector<shields_ui::mojom::ScriptletPtr> scriptlets;
        if (resources.is_list()) {
          for (const base::Value& resource : resources.GetList()) {
            const auto* dict = resource.GetIfDict();
            const std::string* name = dict ? dict->FindString("name") : nullptr;
            const std::string* content =
                dict ? dict->FindString("content") : nullptr;
            std::string code;
            if (name && content && base::Base64Decode(*content, &code)) {
              scriptlets.push_back(
                  shields_ui::mojom::Scriptlet::New(*name, std::move(code)));
            }
          }
        }
        std::move(callback).Run(std::move(scriptlets));
      },
      mojo::WrapCallbackWithDefaultInvokeIfNotRun(
          std::move(callback),
          std::vector<shields_ui::mojom::ScriptletPtr>())));
}

void ShieldsPageHandler::SaveScriptlet(
    shields_ui::mojom::ScriptletPtr scriptlet,
    SaveScriptletCallback callback) {
  auto resource = base::Value(
      base::DictValue()
          .Set("name", scriptlet->name)
          .Set("kind", base::DictValue().Set("mime", kScriptletType))
          .Set("content", base::Base64Encode(scriptlet->code)));
  auto update = base::BindOnce(
      [](base::WeakPtr<ShieldsPageHandler> handler, std::string name,
         base::Value resource, base::OnceCallback<void(bool)> callback,
         ScriptletStatus status) {
        if (handler && status == ScriptletStatus::kAlreadyExists) {
          AdBlock().custom_resource_provider()->UpdateResource(
              handler->profile_->GetPrefs(), name, resource,
              ToBool(std::move(callback)));
          return;
        }
        std::move(callback).Run(status == ScriptletStatus::kOk);
      },
      weak_factory_.GetWeakPtr(), scriptlet->name, resource.Clone(),
      mojo::WrapCallbackWithDefaultInvokeIfNotRun(std::move(callback), false));
  AdBlock().custom_resource_provider()->AddResource(
      profile_->GetPrefs(), resource, std::move(update));
}

void ShieldsPageHandler::RemoveScriptlet(const std::string& name,
                                         RemoveScriptletCallback callback) {
  AdBlock().custom_resource_provider()->RemoveResource(
      profile_->GetPrefs(), name,
      ToBool(mojo::WrapCallbackWithDefaultInvokeIfNotRun(std::move(callback),
                                                         false)));
}

void ShieldsPageHandler::OnServiceUpdateEvent() {
  page_->OnSubscriptionsChanged();
}

void ShieldsPageHandler::OnContentSettingChanged(
    const ContentSettingsPattern& primary_pattern,
    const ContentSettingsPattern& secondary_pattern,
    ContentSettingsTypeSet content_type_set) {
  if (primary_pattern == ContentSettingsPattern::Wildcard() ||
      secondary_pattern == ContentSettingsPattern::Wildcard()) {
    page_->OnDefaultsChanged();
  }
}

void ShieldsPageHandler::OnPrefChanged() {
  page_->OnDefaultsChanged();
}

void ShieldsPageHandler::OnCustomFiltersChanged() {
  page_->OnCustomFiltersChanged();
}
