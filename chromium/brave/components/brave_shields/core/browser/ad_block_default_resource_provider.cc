// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/components/brave_shields/core/browser/ad_block_default_resource_provider.h"

#include <string>
#include <utility>

#include "base/functional/bind.h"
#include "base/task/thread_pool.h"
#include "third_party/shields_resources/grit/shields_resources.h"
#include "ui/base/resource/resource_bundle.h"

namespace brave_shields {

AdBlockDefaultResourceProvider::AdBlockDefaultResourceProvider(
    component_updater::ComponentUpdateService* cus) {}

AdBlockDefaultResourceProvider::~AdBlockDefaultResourceProvider() = default;

void AdBlockDefaultResourceProvider::LoadResources(
    base::OnceCallback<void(AdblockResourceStorageBox)> cb) {
  // Decompressing them takes a moment
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock()}, base::BindOnce([] {
        return ui::ResourceBundle::GetSharedInstance().LoadDataResourceString(
            IDR_SHIELDS_RESOURCES_JSON);
      }),
      base::BindOnce(
          [](base::OnceCallback<void(AdblockResourceStorageBox)> cb,
             const std::string& resources_json) {
            std::move(cb).Run(adblock::new_resource_storage(resources_json));
          },
          std::move(cb)));
}

}  // namespace brave_shields
