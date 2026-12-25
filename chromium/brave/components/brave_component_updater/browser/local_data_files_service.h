// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.
#ifndef BRAVE_COMPONENTS_BRAVE_COMPONENT_UPDATER_BROWSER_LOCAL_DATA_FILES_SERVICE_H_
#define BRAVE_COMPONENTS_BRAVE_COMPONENT_UPDATER_BROWSER_LOCAL_DATA_FILES_SERVICE_H_

#include "base/component_export.h"
#include "base/files/file_path.h"
#include "base/memory/weak_ptr.h"
#include "base/observer_list.h"

namespace brave_component_updater {

class LocalDataFilesObserver;

// Provides the data files for debouncing, HTTPS upgrades and web compatibility.
// Has the interface of brave-core's class, but downloads the files directly.
class COMPONENT_EXPORT(BRAVE_COMPONENT_UPDATER) LocalDataFilesService {
 public:
  LocalDataFilesService();
  LocalDataFilesService(const LocalDataFilesService&) = delete;
  LocalDataFilesService& operator=(const LocalDataFilesService&) = delete;
  ~LocalDataFilesService();

  // Has to be called after all observers were added.
  bool Start();
  bool IsInitialized() const { return initialized_; }
  void AddObserver(LocalDataFilesObserver* observer);
  void RemoveObserver(LocalDataFilesObserver* observer);

 private:
  void OnFilesReady(const base::FilePath& directory);

  bool initialized_ = false;
  base::ObserverList<LocalDataFilesObserver>::Unchecked observers_;
  base::WeakPtrFactory<LocalDataFilesService> weak_factory_{this};
};

}  // namespace brave_component_updater

#endif  // BRAVE_COMPONENTS_BRAVE_COMPONENT_UPDATER_BROWSER_LOCAL_DATA_FILES_SERVICE_H_
