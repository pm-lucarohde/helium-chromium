// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_BRAVE_BROWSER_PROCESS_IMPL_H_
#define BRAVE_BROWSER_BRAVE_BROWSER_PROCESS_IMPL_H_

#include <memory>

#include "brave/browser/brave_browser_process.h"

namespace query_filter {
class QueryFilterLoader;
}  // namespace query_filter

class BraveBrowserProcessImpl : public BraveBrowserProcess {
 public:
  BraveBrowserProcessImpl();
  BraveBrowserProcessImpl(const BraveBrowserProcessImpl&) = delete;
  BraveBrowserProcessImpl& operator=(const BraveBrowserProcessImpl&) = delete;
  ~BraveBrowserProcessImpl() override;

  // Starts the downloads of the filter lists and data files.
  void Start();

  // BraveBrowserProcess:
  brave_shields::AdBlockService* ad_block_service() override;
  debounce::DebounceComponentInstaller* debounce_component_installer() override;
  https_upgrade_exceptions::HttpsUpgradeExceptionsService*
  https_upgrade_exceptions_service() override;
  brave_component_updater::LocalDataFilesService* local_data_files_service()
      override;

 private:
  // Has to outlive its observers below.
  std::unique_ptr<brave_component_updater::LocalDataFilesService>
      local_data_files_service_;
  std::unique_ptr<debounce::DebounceComponentInstaller>
      debounce_component_installer_;
  std::unique_ptr<https_upgrade_exceptions::HttpsUpgradeExceptionsService>
      https_upgrade_exceptions_service_;
  std::unique_ptr<query_filter::QueryFilterLoader> query_filter_loader_;
  std::unique_ptr<brave_shields::AdBlockService> ad_block_service_;
};

#endif  // BRAVE_BROWSER_BRAVE_BROWSER_PROCESS_IMPL_H_
