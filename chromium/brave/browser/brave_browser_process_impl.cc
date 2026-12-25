// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/brave_browser_process_impl.h"

#include "base/feature_list.h"
#include "base/files/file_path.h"
#include "base/task/thread_pool.h"
#include "brave/browser/brave_shields/ad_block_subscription_download_manager_getter.h"
#include "brave/components/brave_component_updater/browser/local_data_files_service.h"
#include "brave/components/brave_shields/content/browser/ad_block_service.h"
#include "brave/components/debounce/core/browser/debounce_component_installer.h"
#include "brave/components/debounce/core/common/features.h"
#include "brave/components/https_upgrade_exceptions/browser/https_upgrade_exceptions_service.h"
#include "brave/components/query_filter/browser/query_filter_loader.h"
#include "brave/components/webcompat/content/browser/webcompat_exceptions_service.h"
#include "brave/components/webcompat/core/common/features.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "components/helium_shields/list_fetcher.h"
#include "content/public/browser/browser_thread.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"

BraveBrowserProcessImpl::BraveBrowserProcessImpl() {
  g_brave_browser_process = this;
}

BraveBrowserProcessImpl::~BraveBrowserProcessImpl() {
  g_brave_browser_process = nullptr;
}

void BraveBrowserProcessImpl::Start() {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  helium_shields::ListFetcher::GetInstance().Start(
      g_browser_process->shared_url_loader_factory(),
      g_browser_process->profile_manager()->user_data_dir().AppendASCII(
          "Shields"));

  // Load the engine now, so that it is ready for the first page.
  ad_block_service();

  // These observe the service, which calls all observers once it starts.
  debounce_component_installer();
  https_upgrade_exceptions_service();
  query_filter_loader_ = std::make_unique<query_filter::QueryFilterLoader>(
      local_data_files_service());
  if (base::FeatureList::IsEnabled(
          webcompat::features::kBraveWebcompatExceptionsService)) {
    webcompat::WebcompatExceptionsService::CreateInstance(
        local_data_files_service());
  }
  local_data_files_service()->Start();
}

brave_shields::AdBlockService* BraveBrowserProcessImpl::ad_block_service() {
  if (!ad_block_service_) {
    ProfileManager* profile_manager = g_browser_process->profile_manager();
    ad_block_service_ = std::make_unique<brave_shields::AdBlockService>(
        g_browser_process->local_state(),
        g_browser_process->GetApplicationLocale(),
        g_browser_process->component_updater(),
        base::ThreadPool::CreateSequencedTaskRunner(
            {base::MayBlock(), base::TaskPriority::USER_BLOCKING,
             base::TaskShutdownBehavior::SKIP_ON_SHUTDOWN}),
        AdBlockSubscriptionDownloadManagerGetter(),
        profile_manager->user_data_dir().Append(
            profile_manager->GetInitialProfileDir()));
  }
  return ad_block_service_.get();
}

debounce::DebounceComponentInstaller*
BraveBrowserProcessImpl::debounce_component_installer() {
  if (!debounce_component_installer_ &&
      base::FeatureList::IsEnabled(debounce::features::kBraveDebounce)) {
    debounce_component_installer_ =
        std::make_unique<debounce::DebounceComponentInstaller>(
            local_data_files_service());
  }
  return debounce_component_installer_.get();
}

https_upgrade_exceptions::HttpsUpgradeExceptionsService*
BraveBrowserProcessImpl::https_upgrade_exceptions_service() {
  if (!https_upgrade_exceptions_service_) {
    https_upgrade_exceptions_service_ =
        https_upgrade_exceptions::HttpsUpgradeExceptionsServiceFactory(
            local_data_files_service());
  }
  return https_upgrade_exceptions_service_.get();
}

brave_component_updater::LocalDataFilesService*
BraveBrowserProcessImpl::local_data_files_service() {
  if (!local_data_files_service_) {
    local_data_files_service_ =
        std::make_unique<brave_component_updater::LocalDataFilesService>();
  }
  return local_data_files_service_.get();
}

namespace https_upgrade_exceptions {

// Declared in chromium_src/chrome/browser/ssl/https_upgrades_interceptor.cc.
HttpsUpgradeExceptionsService* GetHttpsUpgradeExceptionsService() {
  return g_brave_browser_process->https_upgrade_exceptions_service();
}

}  // namespace https_upgrade_exceptions
