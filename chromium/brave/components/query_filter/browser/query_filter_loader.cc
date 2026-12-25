// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/components/query_filter/browser/query_filter_loader.h"

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/task/thread_pool.h"
#include "brave/components/brave_component_updater/browser/dat_file_util.h"
#include "brave/components/brave_component_updater/browser/local_data_files_service.h"
#include "brave/components/query_filter/browser/query_filter_data.h"
#include "brave/components/query_filter/common/constants.h"

namespace query_filter {

QueryFilterLoader::QueryFilterLoader(
    brave_component_updater::LocalDataFilesService* local_data_files_service)
    : LocalDataFilesObserver(local_data_files_service) {}

QueryFilterLoader::~QueryFilterLoader() = default;

void QueryFilterLoader::OnComponentReady(const std::string& component_id,
                                         const base::FilePath& install_dir,
                                         const std::string& manifest) {
  // The other files are in the same versioned directory.
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock()},
      base::BindOnce(
          &brave_component_updater::GetDATFileAsString,
          install_dir.AppendASCII("1").AppendASCII(kQueryFilterJsonFile)),
      base::BindOnce(&QueryFilterLoader::OnFileRead,
                     weak_factory_.GetWeakPtr()));
}

void QueryFilterLoader::OnFileRead(const std::string& contents) {
  // Logs why it can't use the rules, and keeps the old ones.
  QueryFilterData::GetInstance()->PopulateDataFromComponent(contents);
}

}  // namespace query_filter
