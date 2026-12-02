// Copyright 2026 Avora. All rights reserved.

#include "chrome/browser/ui/views/avora/avora_bubble.h"

#include "base/functional/bind.h"
#include "base/location.h"
#include "base/task/sequenced_task_runner.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/widget/widget.h"

namespace avora {

views::Widget* CreateAvoraBubble(
    std::unique_ptr<views::BubbleDialogDelegate> delegate) {
  views::BubbleDialogDelegate* raw = delegate.get();
  // WindowClosing runs in every teardown path (Close(), CloseNow(), or the
  // browser window closing underneath), while the widget is still alive.
  raw->RegisterWindowClosingCallback(base::BindOnce(
      [](views::BubbleDialogDelegate* d) {
        // Stop watching the anchor's widget now, the same way Chromium does
        // when the anchor's widget goes away first.
        d->SetAnchorView(nullptr);
        // The rest of the teardown, including DeleteDelegate(), finishes
        // synchronously after this, so the delegate can go on the next task.
        base::SequencedTaskRunner::GetCurrentDefault()->DeleteSoon(FROM_HERE,
                                                                   d);
      },
      base::Unretained(raw)));
  return views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::move(delegate),
      views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET);
}

}  // namespace avora
