// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/shields_content_browser_client.h"

#include <string>
#include <utility>

#include "base/containers/span.h"
#include "base/feature_list.h"
#include "base/functional/bind.h"
#include "base/memory/weak_ptr.h"
#include "base/task/single_thread_task_runner.h"
#include "brave/browser/brave_browser_process.h"
#include "brave/browser/brave_shields/brave_shields_settings_service_factory.h"
#include "brave/browser/brave_shields/brave_shields_web_contents_observer.h"
#include "brave/browser/cosmetic_filters/cosmetic_filters_tab_helper.h"
#include "brave/browser/debounce/debounce_service_factory.h"
#include "brave/browser/ephemeral_storage/ephemeral_storage_service_factory.h"
#include "brave/browser/ephemeral_storage/ephemeral_storage_tab_helper.h"
#include "brave/browser/net/brave_proxying_url_loader_factory.h"
#include "brave/browser/net/brave_proxying_web_socket.h"
#include "brave/browser/shields_main_extra_parts.h"
#include "brave/components/body_sniffer/body_sniffer_throttle.h"
#include "brave/components/brave_shields/content/browser/ad_block_service.h"
#include "brave/components/brave_shields/content/browser/brave_shields_util.h"
#include "brave/components/brave_shields/content/browser/domain_block_navigation_throttle.h"
#include "brave/components/brave_shields/core/browser/brave_shields_settings_service.h"
#include "brave/components/brave_shields/core/browser/brave_shields_utils.h"
#include "brave/components/brave_shields/core/common/brave_shields.mojom.h"
#include "brave/components/containers/content/browser/storage_partition_utils.h"
#include "brave/components/containers/core/common/features.h"
#include "brave/components/cosmetic_filters/browser/cosmetic_filters_resources.h"
#include "brave/components/cosmetic_filters/common/cosmetic_filters.mojom.h"
#include "brave/components/de_amp/browser/de_amp_body_handler.h"
#include "brave/components/debounce/content/browser/debounce_navigation_throttle.h"
#include "brave/components/query_filter/browser/query_filter_throttle.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/chrome_browser_main.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/user_prefs/user_prefs.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle_registry.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/render_process_host.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/referrer.h"
#include "content/public/common/url_constants.h"
#include "extensions/common/constants.h"
#include "mojo/public/cpp/bindings/binder_map.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "mojo/public/cpp/bindings/self_owned_receiver.h"
#include "net/base/net_errors.h"
#include "services/network/public/cpp/resource_request.h"
#include "third_party/blink/public/common/associated_interfaces/associated_interface_registry.h"
#include "third_party/blink/public/common/loader/url_loader_throttle.h"
#include "third_party/blink/public/mojom/loader/resource_load_info.mojom-shared.h"

namespace {

void BindCosmeticFiltersResources(
    content::RenderFrameHost* render_frame_host,
    mojo::PendingReceiver<cosmetic_filters::mojom::CosmeticFiltersResources>
        receiver) {
  g_brave_browser_process->ad_block_service()->AsyncCall(base::BindOnce(
      [](mojo::PendingReceiver<
             cosmetic_filters::mojom::CosmeticFiltersResources> receiver,
         brave_shields::AdBlockEngineWrapper* engine_wrapper) {
        mojo::MakeSelfOwnedReceiver(
            std::make_unique<cosmetic_filters::CosmeticFiltersResources>(
                engine_wrapper),
            std::move(receiver));
      },
      std::move(receiver)));
}

bool IsInternalUrl(const GURL& url) {
  return url.SchemeIs(content::kChromeUIScheme) ||
         url.SchemeIs(extensions::kExtensionScheme);
}

}  // namespace

ShieldsContentBrowserClient::ShieldsContentBrowserClient() = default;
ShieldsContentBrowserClient::~ShieldsContentBrowserClient() = default;

std::unique_ptr<content::BrowserMainParts>
ShieldsContentBrowserClient::CreateBrowserMainParts(bool is_integration_test) {
  auto main_parts =
      ChromeContentBrowserClient::CreateBrowserMainParts(is_integration_test);
  static_cast<ChromeBrowserMainParts*>(main_parts.get())
      ->AddParts(std::make_unique<ShieldsMainExtraParts>());
  return main_parts;
}

void ShieldsContentBrowserClient::
    RegisterAssociatedInterfaceBindersForRenderFrameHost(
        content::RenderFrameHost& render_frame_host,
        blink::AssociatedInterfaceRegistry& associated_registry) {
  associated_registry.AddInterface<
      brave_shields::mojom::BraveShieldsHost>(base::BindRepeating(
      [](content::RenderFrameHost* render_frame_host,
         mojo::PendingAssociatedReceiver<brave_shields::mojom::BraveShieldsHost>
             receiver) {
        brave_shields::BraveShieldsWebContentsObserver::BindBraveShieldsHost(
            std::move(receiver), render_frame_host);
      },
      &render_frame_host));
  associated_registry.AddInterface<
      cosmetic_filters::mojom::CosmeticFiltersHandler>(base::BindRepeating(
      &cosmetic_filters::CosmeticFiltersTabHelper::BindCosmeticFiltersHandler,
      &render_frame_host));
  ChromeContentBrowserClient::
      RegisterAssociatedInterfaceBindersForRenderFrameHost(render_frame_host,
                                                           associated_registry);
}

void ShieldsContentBrowserClient::RegisterBrowserInterfaceBindersForFrame(
    content::RenderFrameHost* render_frame_host,
    mojo::BinderMapWithContext<content::RenderFrameHost*>* map) {
  ChromeContentBrowserClient::RegisterBrowserInterfaceBindersForFrame(
      render_frame_host, map);
  map->Add<cosmetic_filters::mojom::CosmeticFiltersResources>(
      base::BindRepeating(&BindCosmeticFiltersResources));
}

std::vector<std::unique_ptr<blink::URLLoaderThrottle>>
ShieldsContentBrowserClient::CreateURLLoaderThrottles(
    const network::ResourceRequest& request,
    content::BrowserContext* browser_context,
    const content::WebContents::Getter& wc_getter,
    content::NavigationUIData* navigation_ui_data,
    content::FrameTreeNodeId frame_tree_node_id,
    std::optional<int64_t> navigation_id) {
  auto throttles = ChromeContentBrowserClient::CreateURLLoaderThrottles(
      request, browser_context, wc_getter, navigation_ui_data,
      frame_tree_node_id, navigation_id);

  // Navigations only, brave_site_hacks_network_delegate_helper.cc handles
  // everything else.
  if (auto throttle = query_filter::QueryFilterThrottle::MaybeCreateThrottle(
          BraveShieldsSettingsServiceFactory::GetForProfile(
              Profile::FromBrowserContext(browser_context)),
          request)) {
    throttles.push_back(std::move(throttle));
  }

  if (request.resource_type ==
          static_cast<int>(blink::mojom::ResourceType::kMainFrame) &&
      wc_getter.Run()) {
    if (auto handler = de_amp::DeAmpBodyHandler::Create(request, wc_getter)) {
      auto throttle = std::make_unique<body_sniffer::BodySnifferThrottle>(
          base::SingleThreadTaskRunner::GetCurrentDefault());
      throttle->AddHandler(std::move(handler));
      throttles.push_back(std::move(throttle));
    }
  }
  return throttles;
}

void ShieldsContentBrowserClient::MaybeHideReferrer(
    content::BrowserContext* browser_context,
    const GURL& request_url,
    const GURL& document_url,
    blink::mojom::ReferrerPtr* referrer) {
  if (IsInternalUrl(document_url) || IsInternalUrl(request_url)) {
    return;
  }
  // Null for irregular profiles, such as the system profile.
  auto* map = HostContentSettingsMapFactory::GetForProfile(browser_context);
  if (!map) {
    return;
  }
  content::Referrer new_referrer;
  if (brave_shields::MaybeChangeReferrer(
          brave_shields::AreReferrersAllowed(map, document_url),
          brave_shields::IsBraveShieldsEnabled(map, document_url),
          (*referrer)->url, request_url, &new_referrer)) {
    (*referrer)->url = new_referrer.url;
    (*referrer)->policy = new_referrer.policy;
  }
}

std::optional<base::UnguessableToken>
ShieldsContentBrowserClient::GetEphemeralStorageToken(
    content::RenderFrameHost* render_frame_host,
    const url::Origin& origin) {
  auto* web_contents =
      content::WebContents::FromRenderFrameHost(render_frame_host);
  if (!web_contents) {
    return std::nullopt;
  }
  auto* tab_helper =
      ephemeral_storage::EphemeralStorageTabHelper::FromWebContents(
          web_contents);
  return tab_helper ? tab_helper->GetEphemeralStorageToken(origin)
                    : std::nullopt;
}

brave_shields::mojom::ShieldsSettingsPtr
ShieldsContentBrowserClient::WorkerGetBraveShieldSettings(
    const GURL& url,
    content::BrowserContext* browser_context,
    const content::StoragePartitionConfig* storage_partition_config) {
  auto* map = HostContentSettingsMapFactory::GetForProfile(browser_context);
  auto* service = BraveShieldsSettingsServiceFactory::GetForProfile(
      Profile::FromBrowserContext(browser_context));
  if (!map || !service) {
    return brave_shields::mojom::ShieldsSettings::New();
  }
  // Containers look like different devices.
  std::string additional_entropy;
  if (storage_partition_config &&
      base::FeatureList::IsEnabled(containers::features::kContainers)) {
    additional_entropy =
        std::string(containers::GetContainerIdFromStoragePartitionConfig(
            *storage_partition_config));
  }
  const auto farbling_level = brave_shields::GetFarblingLevel(map, url);
  return brave_shields::mojom::ShieldsSettings::New(
      farbling_level,
      farbling_level == brave_shields::mojom::FarblingLevel::OFF
          ? base::Token()
          : service->GetFarblingToken(url,
                                      base::as_byte_span(additional_entropy)),
      std::vector<std::string>(),
      brave_shields::IsReduceLanguageEnabledForProfile(
          user_prefs::UserPrefs::Get(browser_context)),
      service->IsJsBlockingEnforced(url), /*hide_brave_brand=*/false);
}

void ShieldsContentBrowserClient::CreateThrottlesForNavigation(
    content::NavigationThrottleRegistry& registry) {
  ChromeContentBrowserClient::CreateThrottlesForNavigation(registry);

  content::BrowserContext* browser_context =
      registry.GetNavigationHandle().GetWebContents()->GetBrowserContext();
  debounce::DebounceNavigationThrottle::MaybeCreateAndAdd(
      registry,
      debounce::DebounceServiceFactory::GetForBrowserContext(browser_context));

  // Null for irregular profiles, such as the system profile.
  auto* host_content_settings_map =
      HostContentSettingsMapFactory::GetForProfile(browser_context);
  if (!host_content_settings_map || !g_brave_browser_process) {
    return;
  }
  auto* ad_block_service = g_brave_browser_process->ad_block_service();
  brave_shields::DomainBlockNavigationThrottle::MaybeCreateAndAdd(
      registry, ad_block_service, ad_block_service->custom_filters_provider(),
      EphemeralStorageServiceFactory::GetForContext(browser_context),
      host_content_settings_map,
      g_browser_process->GetApplicationLocale());
}

void ShieldsContentBrowserClient::WillCreateURLLoaderFactory(
    content::BrowserContext* browser_context,
    content::RenderFrameHost* frame,
    int render_process_id,
    URLLoaderFactoryType type,
    const url::Origin& request_initiator,
    const net::IsolationInfo& isolation_info,
    std::optional<int64_t> navigation_id,
    ukm::SourceIdObj ukm_source_id,
    network::URLLoaderFactoryBuilder& factory_builder,
    mojo::PendingRemote<network::mojom::TrustedURLLoaderHeaderClient>*
        header_client,
    bool* bypass_redirect_checks,
    bool* disable_secure_dns,
    network::mojom::URLLoaderFactoryOverridePtr* factory_override,
    scoped_refptr<base::SequencedTaskRunner> navigation_response_task_runner,
    bool is_for_network_service) {
  auto* proxy = BraveProxyingURLLoaderFactory<base::WeakPtr>::MaybeProxyRequest(
      browser_context, frame, factory_builder, type, request_initiator,
      isolation_info, navigation_id, navigation_response_task_runner);

  ChromeContentBrowserClient::WillCreateURLLoaderFactory(
      browser_context, frame, render_process_id, type, request_initiator,
      isolation_info, navigation_id, ukm_source_id, factory_builder,
      header_client, bypass_redirect_checks, disable_secure_dns,
      factory_override, navigation_response_task_runner,
      is_for_network_service);

  // The proxy sits outside of Chromium's own ones, so it has to allow the
  // otherwise unsafe redirects that they allow.
  if (proxy && bypass_redirect_checks) {
    proxy->set_bypass_redirect_checks(*bypass_redirect_checks);
  }
}

bool ShieldsContentBrowserClient::WillInterceptWebSocket(
    content::RenderFrameHost* frame) {
  return true;
}

void ShieldsContentBrowserClient::CreateWebSocketWithFrameId(
    content::RenderFrameHost* frame,
    WebSocketFactory factory,
    const GURL& url,
    const net::SiteForCookies& site_for_cookies,
    const std::optional<std::string>& user_agent,
    mojo::PendingRemote<network::mojom::WebSocketHandshakeClient>
        handshake_client,
    WebSocketOptions options,
    int process_id,
    const url::Origin& initiator_origin) {
  content::BrowserContext* browser_context = nullptr;
  content::GlobalRenderFrameHostToken render_frame_token;
  url::Origin request_initiator;
  if (frame) {
    browser_context = frame->GetBrowserContext();
    render_frame_token = frame->GetGlobalFrameToken();
    request_initiator = frame->GetLastCommittedOrigin();
  } else {
    // Shared and service workers have no frame.
    auto* process = content::RenderProcessHost::FromID(process_id);
    if (!process) {
      mojo::Remote<network::mojom::WebSocketHandshakeClient> client(
          std::move(handshake_client));
      client->OnFailure(std::string(), net::ERR_FAILED, 0);
      return;
    }
    browser_context = process->GetBrowserContext();
    request_initiator = initiator_origin;
  }

  auto* proxy = BraveProxyingWebSocket<base::WeakPtr>::ProxyWebSocket(
      browser_context, render_frame_token, request_initiator,
      std::move(factory), url, site_for_cookies, user_agent);
  if (ChromeContentBrowserClient::WillInterceptWebSocket(frame)) {
    ChromeContentBrowserClient::CreateWebSocket(
        frame, proxy->CreateWebSocketFactory(), url, site_for_cookies,
        user_agent, std::move(handshake_client), std::move(options));
  } else {
    proxy->Start(std::move(handshake_client), std::move(options.header_client));
  }
}
