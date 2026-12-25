// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.
#include "brave/components/brave_component_updater/browser/local_data_files_service.h"

#include <string>
#include <utility>

#include "base/functional/bind.h"
#include "base/strings/strcat.h"
#include "brave/components/brave_component_updater/browser/local_data_files_observer.h"
#include "components/helium_shields/list_fetcher.h"
#include "url/gurl.h"

namespace brave_component_updater {

namespace {

constexpr char kBundleId[] = "local-data";
constexpr char kSource[] =
    "https://raw.githubusercontent.com/brave/adblock-lists/master/brave-lists/";
constexpr const char* kFiles[] = {
    "debounce.json",
    "https-upgrade-exceptions-list.txt",
    "query-filter.json",
    "webcompat-exceptions.json",
};

}  // namespace

LocalDataFilesService::LocalDataFilesService() = default;

LocalDataFilesService::~LocalDataFilesService() {
  for (auto& observer : observers_) {
    observer.OnLocalDataFilesServiceDestroyed();
  }
}

bool LocalDataFilesService::Start() {
  if (initialized_) {
    return true;
  }
  helium_shields::ListFetcher::Bundle bundle;
  bundle.id = kBundleId;
  bundle.merge = false;
  for (const char* file : kFiles) {
    bundle.sources.emplace_back(base::StrCat({kSource, file}));
  }
  bundle.on_ready = base::BindRepeating(&LocalDataFilesService::OnFilesReady,
                                        weak_factory_.GetWeakPtr());
  helium_shields::ListFetcher::GetInstance().Register(std::move(bundle));
  initialized_ = true;
  return true;
}

void LocalDataFilesService::AddObserver(LocalDataFilesObserver* observer) {
  observers_.AddObserver(observer);
}

void LocalDataFilesService::RemoveObserver(LocalDataFilesObserver* observer) {
  observers_.RemoveObserver(observer);
}

void LocalDataFilesService::OnFilesReady(const base::FilePath& directory) {
  for (auto& observer : observers_) {
    observer.OnComponentReady(kBundleId, directory, std::string());
  }
}

}  // namespace brave_component_updater
