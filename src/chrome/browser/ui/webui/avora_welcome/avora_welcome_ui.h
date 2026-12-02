// Copyright 2026 Avora. All rights reserved.

#ifndef CHROME_BROWSER_UI_WEBUI_AVORA_WELCOME_AVORA_WELCOME_UI_H_
#define CHROME_BROWSER_UI_WEBUI_AVORA_WELCOME_AVORA_WELCOME_UI_H_

#include "content/public/browser/web_ui_controller.h"
#include "content/public/browser/webui_config.h"

// chrome://avora-welcome (avora::kWelcomeURL), the page a new profile opens
// on first run and Help > Tips & Tricks shows.
class AvoraWelcomeUI;

class AvoraWelcomeUIConfig : public content::DefaultWebUIConfig<AvoraWelcomeUI> {
 public:
  AvoraWelcomeUIConfig();
};

class AvoraWelcomeUI : public content::WebUIController {
 public:
  explicit AvoraWelcomeUI(content::WebUI* web_ui);

  AvoraWelcomeUI(const AvoraWelcomeUI&) = delete;
  AvoraWelcomeUI& operator=(const AvoraWelcomeUI&) = delete;

  ~AvoraWelcomeUI() override;
};

#endif  // CHROME_BROWSER_UI_WEBUI_AVORA_WELCOME_AVORA_WELCOME_UI_H_
