// Copyright 2026 Avora. All rights reserved.

#include "chrome/browser/ui/views/avora/avora_favicon_fetcher.h"

#include "base/containers/span.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/time/time.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/favicon/core/favicon_service.h"
#include "components/favicon_base/favicon_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "content/public/browser/storage_partition.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/data_decoder/public/cpp/decode_image.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/fetch_api.mojom-shared.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "ui/gfx/geometry/size.h"

namespace avora {

namespace {

const char kUserDataKey[] = "avora_favicon_fetcher";

// Favicons are small; anything bigger isn't one.
constexpr size_t kMaxIconBytes = 256 * 1024;
constexpr base::TimeDelta kTimeout = base::Seconds(15);
// ICO files hold several sizes; the decoder picks the one nearest this.
constexpr int kDesiredSize = 32;

constexpr net::NetworkTrafficAnnotationTag kTrafficAnnotation =
    net::DefineNetworkTrafficAnnotation("avora_sidebar_favicon", R"(
        semantics {
          sender: "Avora Sidebar Favicons"
          description:
            "Fetches a site's /favicon.ico so a Favorite or pinned item that "
            "was added on another device, and whose page hasn't been opened "
            "on this one, shows the site's icon in the sidebar."
          trigger:
            "The sidebar shows a Favorite or pinned item that has no icon "
            "stored on this device. Each site is asked at most once per "
            "session, and not again once an icon is stored."
          data: "None beyond the request for the icon itself."
          destination: WEBSITE
        }
        policy {
          cookies_allowed: NO
          setting:
            "Removing the Favorite or pinned item stops it. There is no "
            "separate setting."
          policy_exception_justification: "Not implemented."
        })");

}  // namespace

AvoraFaviconFetcher::Request::Request() = default;
AvoraFaviconFetcher::Request::Request(Request&&) = default;
AvoraFaviconFetcher::Request& AvoraFaviconFetcher::Request::operator=(
    Request&&) = default;
AvoraFaviconFetcher::Request::~Request() = default;

// static
AvoraFaviconFetcher* AvoraFaviconFetcher::GetForProfile(Profile* profile) {
  if (!profile || profile->IsOffTheRecord()) {
    return nullptr;
  }
  auto* fetcher =
      static_cast<AvoraFaviconFetcher*>(profile->GetUserData(kUserDataKey));
  if (!fetcher) {
    auto owned = std::make_unique<AvoraFaviconFetcher>(profile);
    fetcher = owned.get();
    profile->SetUserData(kUserDataKey, std::move(owned));
  }
  return fetcher;
}

AvoraFaviconFetcher::AvoraFaviconFetcher(Profile* profile)
    : profile_(profile) {}

AvoraFaviconFetcher::~AvoraFaviconFetcher() = default;

void AvoraFaviconFetcher::Fetch(const GURL& page_url, IconCallback callback) {
  if (!page_url.is_valid() || !page_url.SchemeIsHTTPOrHTTPS()) {
    return;
  }
  const url::Origin origin = url::Origin::Create(page_url);
  if (missing_.count(origin)) {
    return;
  }
  if (auto it = icons_.find(origin); it != icons_.end()) {
    Store(page_url, it->second.first, it->second.second);
    std::move(callback).Run(it->second.second);
    return;
  }
  if (auto it = requests_.find(origin); it != requests_.end()) {
    it->second.waiters.emplace_back(page_url, std::move(callback));
    return;
  }

  Request& request = requests_[origin];
  request.icon_url = origin.GetURL().Resolve("/favicon.ico");
  request.waiters.emplace_back(page_url, std::move(callback));

  auto resource = std::make_unique<network::ResourceRequest>();
  resource->url = request.icon_url;
  resource->credentials_mode = network::mojom::CredentialsMode::kOmit;
  request.loader =
      network::SimpleURLLoader::Create(std::move(resource), kTrafficAnnotation);
  request.loader->SetTimeoutDuration(kTimeout);
  request.loader->DownloadToString(
      profile_->GetDefaultStoragePartition()
          ->GetURLLoaderFactoryForBrowserProcess()
          .get(),
      base::BindOnce(&AvoraFaviconFetcher::OnDownloaded,
                     weak_factory_.GetWeakPtr(), origin),
      kMaxIconBytes);
}

void AvoraFaviconFetcher::OnDownloaded(const url::Origin& origin,
                                       std::optional<std::string> body) {
  auto it = requests_.find(origin);
  if (it == requests_.end()) {
    return;
  }
  it->second.loader.reset();
  if (!body || body->empty()) {
    OnDecoded(origin, SkBitmap());
    return;
  }
  // Decoded out of process: the bytes are whatever the site sent.
  data_decoder::DecodeImageIsolated(
      base::as_byte_span(*body), data_decoder::mojom::ImageCodec::kDefault,
      /*shrink_to_fit=*/true, data_decoder::kDefaultMaxSizeInBytes,
      gfx::Size(kDesiredSize, kDesiredSize),
      base::BindOnce(&AvoraFaviconFetcher::OnDecoded,
                     weak_factory_.GetWeakPtr(), origin));
}

void AvoraFaviconFetcher::OnDecoded(const url::Origin& origin,
                                    const SkBitmap& bitmap) {
  auto it = requests_.find(origin);
  if (it == requests_.end()) {
    return;
  }
  Request request = std::move(it->second);
  requests_.erase(it);

  // A login page or an error page decodes to nothing.
  if (bitmap.drawsNothing()) {
    missing_.insert(origin);
    return;
  }
  const gfx::Image icon = gfx::Image::CreateFrom1xBitmap(bitmap);
  icons_[origin] = {request.icon_url, icon};
  for (auto& [page_url, callback] : request.waiters) {
    Store(page_url, request.icon_url, icon);
    std::move(callback).Run(icon);
  }
}

void AvoraFaviconFetcher::Store(const GURL& page_url,
                                const GURL& icon_url,
                                const gfx::Image& icon) {
  favicon::FaviconService* service = FaviconServiceFactory::GetForProfile(
      profile_, ServiceAccessType::EXPLICIT_ACCESS);
  if (!service) {
    return;
  }
  // A no-op once the page has an icon of its own.
  service->SetOnDemandFavicons(page_url, icon_url,
                               favicon_base::IconType::kFavicon, icon,
                               base::DoNothing());
}

}  // namespace avora
