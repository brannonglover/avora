import posthog from "posthog-js";

// PostHog's project key is public by design: it can only send events, not read
// them. Without it (local dev, previews without the variable) nothing is sent.
export const posthogKey = process.env.NEXT_PUBLIC_POSTHOG_KEY;

export type DownloadPlacement = "hero" | "download-section" | "sidebar";

// A click on a Download button. The DMG comes from GitHub Releases, so this is
// intent to download, which is as close as the site can see.
export function trackDownload(placement: DownloadPlacement, version: string) {
  if (!posthogKey) return;
  // A beacon survives the page being left, which a cross-origin download link can do.
  posthog.capture(
    "download_clicked",
    { placement, version },
    { transport: "sendBeacon" },
  );
}

// How a visitor who isn't on a Mac sent themselves the link: the phone's share
// sheet (AirDrop, Messages, Mail...), the clipboard, or their mail app.
export type LinkSendMethod = "share" | "copy" | "email";

export function trackLinkSent(method: LinkSendMethod, placement: DownloadPlacement) {
  if (!posthogKey) return;
  posthog.capture(
    "download_link_sent",
    { method, placement },
    { transport: "sendBeacon" },
  );
}

export type AppStorePlacement = DownloadPlacement | "iphone-section";

// A click through to the iPhone and iPad app. Kept apart from download_clicked,
// which is only ever the Mac app.
export function trackAppStore(placement: AppStorePlacement) {
  if (!posthogKey) return;
  posthog.capture(
    "app_store_clicked",
    { placement },
    { transport: "sendBeacon" },
  );
}
