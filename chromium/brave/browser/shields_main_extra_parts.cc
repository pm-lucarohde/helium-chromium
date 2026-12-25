// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/shields_main_extra_parts.h"

#include "brave/browser/brave_browser_process_impl.h"
#include "brave/browser/brave_shields/ad_block_pref_service_factory.h"
#include "brave/browser/brave_shields/brave_shields_settings_service_factory.h"
#include "brave/browser/brave_shields/filter_list_service_factory.h"
#include "brave/browser/debounce/debounce_service_factory.h"
#include "brave/browser/ephemeral_storage/ephemeral_storage_service_factory.h"

ShieldsMainExtraParts::ShieldsMainExtraParts() = default;
ShieldsMainExtraParts::~ShieldsMainExtraParts() = default;

void ShieldsMainExtraParts::PreCreateThreads() {
  browser_process_ = std::make_unique<BraveBrowserProcessImpl>();

  // Chromium does not allow new factories once profiles are created.
  BraveShieldsSettingsServiceFactory::GetInstance();
  brave_shields::AdBlockPrefServiceFactory::GetInstance();
  brave_shields::FilterListServiceFactory::GetInstance();
  debounce::DebounceServiceFactory::GetInstance();
  EphemeralStorageServiceFactory::GetInstance();
}

void ShieldsMainExtraParts::PostProfileInit(Profile* profile,
                                            bool is_initial_profile) {
  if (is_initial_profile) {
    browser_process_->Start();
  }
}

void ShieldsMainExtraParts::PostDestroyThreads() {
  // The engine has to outlive the thread that it runs on.
  browser_process_.reset();
}
