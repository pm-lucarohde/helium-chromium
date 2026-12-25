// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef BRAVE_BROWSER_SHIELDS_CONTENT_BROWSER_CLIENT_H_
#define BRAVE_BROWSER_SHIELDS_CONTENT_BROWSER_CLIENT_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "chrome/browser/chrome_content_browser_client.h"

// Adds the hooks of Shields to Chromium's client.
class ShieldsContentBrowserClient : public ChromeContentBrowserClient {
 public:
  ShieldsContentBrowserClient();
  ShieldsContentBrowserClient(const ShieldsContentBrowserClient&) = delete;
  ShieldsContentBrowserClient& operator=(const ShieldsContentBrowserClient&) =
      delete;
  ~ShieldsContentBrowserClient() override;

  // ChromeContentBrowserClient:
  std::unique_ptr<content::BrowserMainParts> CreateBrowserMainParts(
      bool is_integration_test) override;
  void RegisterAssociatedInterfaceBindersForRenderFrameHost(
      content::RenderFrameHost& render_frame_host,
      blink::AssociatedInterfaceRegistry& associated_registry) override;
  void RegisterBrowserInterfaceBindersForFrame(
      content::RenderFrameHost* render_frame_host,
      mojo::BinderMapWithContext<content::RenderFrameHost*>* map) override;
  std::vector<std::unique_ptr<blink::URLLoaderThrottle>>
  CreateURLLoaderThrottles(
      const network::ResourceRequest& request,
      content::BrowserContext* browser_context,
      const content::WebContents::Getter& wc_getter,
      content::NavigationUIData* navigation_ui_data,
      content::FrameTreeNodeId frame_tree_node_id,
      std::optional<int64_t> navigation_id) override;
  void MaybeHideReferrer(content::BrowserContext* browser_context,
                         const GURL& request_url,
                         const GURL& document_url,
                         blink::mojom::ReferrerPtr* referrer) override;
  std::optional<base::UnguessableToken> GetEphemeralStorageToken(
      content::RenderFrameHost* render_frame_host,
      const url::Origin& origin) override;
  brave_shields::mojom::ShieldsSettingsPtr WorkerGetBraveShieldSettings(
      const GURL& url,
      content::BrowserContext* browser_context,
      const content::StoragePartitionConfig* storage_partition_config) override;
  void CreateThrottlesForNavigation(
      content::NavigationThrottleRegistry& registry) override;
  void WillCreateURLLoaderFactory(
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
      bool is_for_network_service) override;
  bool WillInterceptWebSocket(content::RenderFrameHost* frame) override;
  void CreateWebSocketWithFrameId(
      content::RenderFrameHost* frame,
      WebSocketFactory factory,
      const GURL& url,
      const net::SiteForCookies& site_for_cookies,
      const std::optional<std::string>& user_agent,
      mojo::PendingRemote<network::mojom::WebSocketHandshakeClient>
          handshake_client,
      WebSocketOptions options,
      int process_id,
      const url::Origin& initiator_origin) override;
};

#endif  // BRAVE_BROWSER_SHIELDS_CONTENT_BROWSER_CLIENT_H_
