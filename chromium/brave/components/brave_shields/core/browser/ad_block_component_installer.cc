// Copyright (c) 2023 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/components/brave_shields/core/browser/ad_block_component_installer.h"

#include <string>
#include <utility>
#include <vector>

#include "brave/components/brave_shields/core/common/brave_shield_constants.h"
#include "components/crx_file/id_util.h"
#include "components/helium_shields/list_fetcher.h"

namespace brave_shields {

namespace {

constexpr char kCatalogUrl[] =
    "https://raw.githubusercontent.com/brave/adblock-resources/master/"
    "filter_lists/list_catalog.json";

}  // namespace

void RegisterAdBlockFilterListCatalogComponent(
    component_updater::ComponentUpdateService* cus,
    OnComponentReadyCallback callback) {
  // In test, |cus| could be nullptr.
  if (!cus) {
    return;
  }

  helium_shields::ListFetcher::Bundle bundle;
  bundle.id = crx_file::id_util::GenerateIdFromHash(
      kAdBlockFilterListCatalogComponentPublicKeySHA256);
  bundle.file_name = "list_catalog.json";
  bundle.sources = {GURL(kCatalogUrl)};
  bundle.on_ready = std::move(callback);
  bundle.preprocess = false;
  helium_shields::ListFetcher::GetInstance().Register(std::move(bundle));
}

void RegisterAdBlockFiltersComponent(
    component_updater::ComponentUpdateService* cus,
    base::span<const uint8_t, crypto::hash::kSha256Size>
        component_public_key_sha256,
    const std::vector<GURL>& sources,
    OnComponentReadyCallback callback) {
  // In test, |cus| could be nullptr.
  if (!cus) {
    return;
  }

  helium_shields::ListFetcher::Bundle bundle;
  bundle.id =
      crx_file::id_util::GenerateIdFromHash(component_public_key_sha256);
  bundle.file_name = "list.txt";
  bundle.sources = sources;
  bundle.on_ready = std::move(callback);
  helium_shields::ListFetcher::GetInstance().Register(std::move(bundle));
}

}  // namespace brave_shields
