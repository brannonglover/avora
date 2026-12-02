// Copyright 2026 Avora. All rights reserved.

#include "chrome/browser/ui/webui/avora_welcome/avora_welcome_ui.h"

#include <string>
#include <string_view>

#include "base/functional/bind.h"
#include "base/memory/ref_counted_memory.h"
#include "chrome/browser/avora/avora_urls.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/webui/avora_welcome/avora_welcome_page.h"
#include "chrome/common/webui_url_constants.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"

namespace {

// The request path arrives with the URL's query and fragment still on it
// (URLDataSource::URLToRequestPath); neither names a file.
std::string_view FilePath(std::string_view path) {
  return path.substr(0, path.find_first_of("?#"));
}

bool ShouldServePage(const std::string& path) {
  const std::string_view file = FilePath(path);
  return file.empty() || file == "index.html";
}

void ServePage(const std::string& path,
               content::WebUIDataSource::GotDataCallback callback) {
  std::move(callback).Run(base::MakeRefCounted<base::RefCountedString>(
      std::string(avora_welcome::kIndexHtml)));
}

}  // namespace

AvoraWelcomeUIConfig::AvoraWelcomeUIConfig()
    : DefaultWebUIConfig(content::kChromeUIScheme, avora::kWelcomeHost) {}

AvoraWelcomeUI::AvoraWelcomeUI(content::WebUI* web_ui)
    : WebUIController(web_ui) {
  content::WebUIDataSource* source = content::WebUIDataSource::CreateAndAdd(
      Profile::FromWebUI(web_ui), avora::kWelcomeHost);
  source->SetRequestFilter(base::BindRepeating(&ShouldServePage),
                           base::BindRepeating(&ServePage));
}

AvoraWelcomeUI::~AvoraWelcomeUI() = default;
