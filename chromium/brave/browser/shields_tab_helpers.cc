// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/shields_tab_helpers.h"

#include "brave/browser/brave_shields/brave_shields_web_contents_observer.h"
#include "brave/browser/ephemeral_storage/ephemeral_storage_service_factory.h"
#include "brave/browser/ephemeral_storage/ephemeral_storage_tab_helper.h"
#include "content/public/browser/web_contents.h"

void AttachShieldsTabHelpers(content::WebContents* web_contents) {
  brave_shields::BraveShieldsWebContentsObserver::CreateForWebContents(
      web_contents);
  // Null for irregular profiles, such as the system profile.
  if (auto* service = EphemeralStorageServiceFactory::GetForContext(
          web_contents->GetBrowserContext())) {
    ephemeral_storage::EphemeralStorageTabHelper::CreateForWebContents(
        web_contents, service);
  }
}
