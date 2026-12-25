// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_BRAVE_BROWSER_PROCESS_H_
#define BRAVE_BROWSER_BRAVE_BROWSER_PROCESS_H_

namespace brave_component_updater {
class LocalDataFilesService;
}  // namespace brave_component_updater

namespace brave_shields {
class AdBlockService;
}  // namespace brave_shields

namespace debounce {
class DebounceComponentInstaller;
}  // namespace debounce

namespace https_upgrade_exceptions {
class HttpsUpgradeExceptionsService;
}  // namespace https_upgrade_exceptions

// The services of Shields that are shared by all profiles. Has the name and the
// accessors of brave-core's class, which the vendored code uses.
class BraveBrowserProcess {
 public:
  virtual ~BraveBrowserProcess() = default;

  virtual brave_shields::AdBlockService* ad_block_service() = 0;
  virtual debounce::DebounceComponentInstaller*
  debounce_component_installer() = 0;
  virtual https_upgrade_exceptions::HttpsUpgradeExceptionsService*
  https_upgrade_exceptions_service() = 0;
  virtual brave_component_updater::LocalDataFilesService*
  local_data_files_service() = 0;
};

// Null before threads are created and after they are destroyed.
extern BraveBrowserProcess* g_brave_browser_process;

#endif  // BRAVE_BROWSER_BRAVE_BROWSER_PROCESS_H_
