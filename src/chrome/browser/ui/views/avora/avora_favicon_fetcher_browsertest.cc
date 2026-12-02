// Copyright 2026 Avora. All rights reserved.

#include "chrome/browser/ui/views/avora/avora_favicon_fetcher.h"

#include <map>
#include <memory>
#include <string>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/path_service.h"
#include "base/synchronization/lock.h"
#include "base/task/cancelable_task_tracker.h"
#include "base/test/run_until.h"
#include "base/test/test_future.h"
#include "base/threading/thread_restrictions.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/common/chrome_paths.h"
#include "chrome/test/base/in_process_browser_test.h"
#include "components/favicon/core/favicon_service.h"
#include "components/favicon_base/favicon_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "content/public/test/browser_test.h"
#include "net/dns/mock_host_resolver.h"
#include "net/http/http_status_code.h"
#include "net/test/embedded_test_server/embedded_test_server.h"
#include "net/test/embedded_test_server/http_request.h"
#include "net/test/embedded_test_server/http_response.h"

namespace avora {

namespace {

// Serves /favicon.ico for icons.example only, and counts every request for it
// by host.
class IconServer {
 public:
  explicit IconServer(std::string png) : png_(std::move(png)) {}

  std::unique_ptr<net::test_server::HttpResponse> Handle(
      const net::test_server::HttpRequest& request) {
    if (request.relative_url != "/favicon.ico") {
      return nullptr;
    }
    std::string host;
    if (auto it = request.headers.find("Host"); it != request.headers.end()) {
      host = it->second.substr(0, it->second.find(':'));
    }
    {
      base::AutoLock lock(lock_);
      ++requests_[host];
    }
    auto response = std::make_unique<net::test_server::BasicHttpResponse>();
    if (host == "icons.example") {
      response->set_content_type("image/png");
      response->set_content(png_);
    } else {
      // What an SSO-guarded site does: a page, not an icon.
      response->set_content_type("text/html");
      response->set_content("<p>Sign in</p>");
    }
    return response;
  }

  int RequestsFor(const std::string& host) {
    base::AutoLock lock(lock_);
    return requests_[host];
  }

 private:
  const std::string png_;
  base::Lock lock_;
  std::map<std::string, int> requests_;
};

}  // namespace

class AvoraFaviconFetcherBrowserTest : public InProcessBrowserTest {
 protected:
  void SetUpOnMainThread() override {
    InProcessBrowserTest::SetUpOnMainThread();
    host_resolver()->AddRule("*", "127.0.0.1");
    std::string png;
    {
      base::ScopedAllowBlockingForTesting allow_blocking;
      base::FilePath data;
      ASSERT_TRUE(base::PathService::Get(chrome::DIR_TEST_DATA, &data));
      ASSERT_TRUE(
          base::ReadFileToString(data.AppendASCII("favicon/icon.png"), &png));
    }
    server_ = std::make_unique<IconServer>(std::move(png));
    embedded_test_server()->RegisterRequestHandler(base::BindRepeating(
        &IconServer::Handle, base::Unretained(server_.get())));
    ASSERT_TRUE(embedded_test_server()->Start());
  }

  GURL PageOn(const std::string& host, const std::string& path) {
    return embedded_test_server()->GetURL(host, path);
  }

  Profile* profile() { return browser()->GetProfile(); }

  // Whether the profile's favicon database has an icon for `page`.
  bool HasStoredIcon(const GURL& page) {
    favicon::FaviconService* service = FaviconServiceFactory::GetForProfile(
        profile(), ServiceAccessType::EXPLICIT_ACCESS);
    base::CancelableTaskTracker tracker;
    base::test::TestFuture<const favicon_base::FaviconRawBitmapResult&> result;
    service->GetRawFaviconForPageURL(page, {favicon_base::IconType::kFavicon},
                                     16, /*fallback_to_host=*/false,
                                     result.GetCallback(), &tracker);
    return result.Get().is_valid();
  }

  std::unique_ptr<IconServer> server_;
};

// A page never loaded here gets its site's icon, stored for later lookups,
// and a second page on that site costs no second request.
IN_PROC_BROWSER_TEST_F(AvoraFaviconFetcherBrowserTest, FetchesAndStoresIcons) {
  AvoraFaviconFetcher* fetcher = AvoraFaviconFetcher::GetForProfile(profile());
  ASSERT_TRUE(fetcher);
  const GURL page = PageOn("icons.example", "/dashboard");
  ASSERT_FALSE(HasStoredIcon(page));

  base::test::TestFuture<const gfx::Image&> icon;
  fetcher->Fetch(page, icon.GetCallback());
  EXPECT_FALSE(icon.Get().IsEmpty());
  ASSERT_TRUE(base::test::RunUntil([&] { return HasStoredIcon(page); }));

  const GURL other = PageOn("icons.example", "/settings");
  base::test::TestFuture<const gfx::Image&> again;
  fetcher->Fetch(other, again.GetCallback());
  EXPECT_FALSE(again.Get().IsEmpty());
  EXPECT_EQ(server_->RequestsFor("icons.example"), 1);
  ASSERT_TRUE(base::test::RunUntil([&] { return HasStoredIcon(other); }));
}

// A site whose /favicon.ico isn't an image gets no icon, and isn't asked
// again.
IN_PROC_BROWSER_TEST_F(AvoraFaviconFetcherBrowserTest,
                       SitesWithoutIconsAreLeft) {
  AvoraFaviconFetcher* fetcher = AvoraFaviconFetcher::GetForProfile(profile());
  ASSERT_TRUE(fetcher);
  bool called = false;
  fetcher->Fetch(
      PageOn("sso.example", "/home"),
      base::BindOnce([](bool* called, const gfx::Image&) { *called = true; },
                     &called));
  ASSERT_TRUE(base::test::RunUntil(
      [&] { return !fetcher->HasPendingFetchesForTesting(); }));
  EXPECT_FALSE(called);

  fetcher->Fetch(PageOn("sso.example", "/other"), base::DoNothing());
  EXPECT_FALSE(fetcher->HasPendingFetchesForTesting());
  EXPECT_EQ(server_->RequestsFor("sso.example"), 1);
  EXPECT_FALSE(HasStoredIcon(PageOn("sso.example", "/home")));
}

// Incognito lookups never reach the network.
IN_PROC_BROWSER_TEST_F(AvoraFaviconFetcherBrowserTest, NoneForIncognito) {
  EXPECT_FALSE(AvoraFaviconFetcher::GetForProfile(
      profile()->GetPrimaryOTRProfile(/*create_if_needed=*/true)));
}

}  // namespace avora
