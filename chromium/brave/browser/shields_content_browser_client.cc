// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "brave/browser/shields_content_browser_client.h"

#include <utility>

#include "base/functional/bind.h"
#include "base/memory/weak_ptr.h"
#include "brave/browser/brave_browser_process.h"
#include "brave/browser/brave_shields/brave_shields_web_contents_observer.h"
#include "brave/browser/net/brave_proxying_url_loader_factory.h"
#include "brave/browser/net/brave_proxying_web_socket.h"
#include "brave/browser/shields_main_extra_parts.h"
#include "brave/components/brave_shields/content/browser/ad_block_service.h"
#include "brave/components/brave_shields/content/browser/domain_block_navigation_throttle.h"
#include "brave/components/brave_shields/core/common/brave_shields.mojom.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/chrome_browser_main.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle_registry.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/render_process_host.h"
#include "content/public/browser/web_contents.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "net/base/net_errors.h"
#include "third_party/blink/public/common/associated_interfaces/associated_interface_registry.h"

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
  ChromeContentBrowserClient::
      RegisterAssociatedInterfaceBindersForRenderFrameHost(render_frame_host,
                                                           associated_registry);
}

void ShieldsContentBrowserClient::CreateThrottlesForNavigation(
    content::NavigationThrottleRegistry& registry) {
  ChromeContentBrowserClient::CreateThrottlesForNavigation(registry);

  // Null for irregular profiles, such as the system profile.
  auto* host_content_settings_map =
      HostContentSettingsMapFactory::GetForProfile(
          registry.GetNavigationHandle()
              .GetWebContents()
              ->GetBrowserContext());
  if (!host_content_settings_map || !g_brave_browser_process) {
    return;
  }
  auto* ad_block_service = g_brave_browser_process->ad_block_service();
  brave_shields::DomainBlockNavigationThrottle::MaybeCreateAndAdd(
      registry, ad_block_service, ad_block_service->custom_filters_provider(),
      /*ephemeral_storage_service=*/nullptr, host_content_settings_map,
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
