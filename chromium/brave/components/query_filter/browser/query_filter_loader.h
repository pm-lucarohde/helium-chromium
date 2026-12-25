// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_COMPONENTS_QUERY_FILTER_BROWSER_QUERY_FILTER_LOADER_H_
#define BRAVE_COMPONENTS_QUERY_FILTER_BROWSER_QUERY_FILTER_LOADER_H_

#include <string>

#include "base/memory/weak_ptr.h"
#include "brave/components/brave_component_updater/browser/local_data_files_observer.h"

namespace query_filter {

// Passes the downloaded rules to QueryFilterData.
class QueryFilterLoader
    : public brave_component_updater::LocalDataFilesObserver {
 public:
  explicit QueryFilterLoader(
      brave_component_updater::LocalDataFilesService* local_data_files_service);
  QueryFilterLoader(const QueryFilterLoader&) = delete;
  QueryFilterLoader& operator=(const QueryFilterLoader&) = delete;
  ~QueryFilterLoader() override;

  // LocalDataFilesObserver:
  void OnComponentReady(const std::string& component_id,
                        const base::FilePath& install_dir,
                        const std::string& manifest) override;

 private:
  void OnFileRead(const std::string& contents);

  base::WeakPtrFactory<QueryFilterLoader> weak_factory_{this};
};

}  // namespace query_filter

#endif  // BRAVE_COMPONENTS_QUERY_FILTER_BROWSER_QUERY_FILTER_LOADER_H_
