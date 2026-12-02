// Copyright 2026 Avora. All rights reserved.

#ifndef CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_FAVICON_FETCHER_H_
#define CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_FAVICON_FETCHER_H_

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/supports_user_data.h"
#include "ui/gfx/image/image.h"
#include "url/gurl.h"
#include "url/origin.h"

class Profile;
class SkBitmap;

namespace network {
class SimpleURLLoader;
}

namespace avora {

// Icons for sidebar pages this Mac has never loaded.
//
// The sidebar reads Favorite and pin icons from the FaviconService, which only
// knows pages that were visited here. A Favorite or pin that arrived from
// another device has none until its page is opened, so its tile would sit
// empty. This fetches the site's /favicon.ico (without cookies) and stores it
// as an on-demand favicon, which the next visit replaces with the page's own
// and which outlives this session, so each site is fetched once.
class AvoraFaviconFetcher : public base::SupportsUserData::Data {
 public:
  using IconCallback = base::OnceCallback<void(const gfx::Image&)>;

  // Null for an off-the-record profile, whose lookups mustn't reach the
  // network or the original profile's favicon database.
  static AvoraFaviconFetcher* GetForProfile(Profile* profile);

  explicit AvoraFaviconFetcher(Profile* profile);
  AvoraFaviconFetcher(const AvoraFaviconFetcher&) = delete;
  AvoraFaviconFetcher& operator=(const AvoraFaviconFetcher&) = delete;
  ~AvoraFaviconFetcher() override;

  // Fetches an icon for `page_url` (http or https) and stores it for that
  // page. `callback` runs with the icon, or not at all when the site has
  // none. A site that had none isn't asked again this session.
  void Fetch(const GURL& page_url, IconCallback callback);

  bool HasPendingFetchesForTesting() const { return !requests_.empty(); }

 private:
  struct Request {
    Request();
    Request(Request&&);
    Request& operator=(Request&&);
    ~Request();

    GURL icon_url;
    std::unique_ptr<network::SimpleURLLoader> loader;
    std::vector<std::pair<GURL, IconCallback>> waiters;
  };

  void OnDownloaded(const url::Origin& origin, std::optional<std::string> body);
  void OnDecoded(const url::Origin& origin, const SkBitmap& bitmap);
  void Store(const GURL& page_url,
             const GURL& icon_url,
             const gfx::Image& icon);

  raw_ptr<Profile> profile_;
  std::map<url::Origin, Request> requests_;
  // This session's results, so pages on a site already fetched need no
  // second request while the favicon database write is in flight.
  std::map<url::Origin, std::pair<GURL, gfx::Image>> icons_;
  std::set<url::Origin> missing_;
  base::WeakPtrFactory<AvoraFaviconFetcher> weak_factory_{this};
};

}  // namespace avora

#endif  // CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_FAVICON_FETCHER_H_
