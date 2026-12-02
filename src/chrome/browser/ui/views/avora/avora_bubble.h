// Copyright 2026 Avora. All rights reserved.

#ifndef CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_BUBBLE_H_
#define CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_BUBBLE_H_

#include <memory>

namespace views {
class BubbleDialogDelegate;
class Widget;
}  // namespace views

namespace avora {

// Creates the widget for one of Avora's popups and frees `delegate` once that
// widget is gone. The widget owns itself, as with
// BubbleDialogDelegate::CreateBubbleDeprecated().
//
// Passing a plain BubbleDialogDelegate straight to CreateBubbleDeprecated()
// leaks it, because only Chromium's own allowlist may mark a delegate as owned
// by its widget. The leaked delegate keeps watching its anchor's widget, so the
// next theme change on the browser window (such as macOS switching appearance)
// reaches a delegate with no widget and crashes in Widget::ThemeChanged().
views::Widget* CreateAvoraBubble(
    std::unique_ptr<views::BubbleDialogDelegate> delegate);

}  // namespace avora

#endif  // CHROME_BROWSER_UI_VIEWS_AVORA_AVORA_BUBBLE_H_
