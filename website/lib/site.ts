// The one address search engines and social previews should see, whichever host
// served the page.
export const siteUrl = "https://www.avorabrowser.com";

// Where the support page, and so the App Store listing, sends people.
export const supportEmail = "support@avorabrowser.com";

export const siteDescription =
  "Avora is a Chromium browser for Mac with vertical tabs, Spaces with their own sign-ins, and Intelligence that explains any page's CSS. Also on iPhone and iPad.";

// The iPhone and iPad app. public/app-store-qr.svg holds the same address, so
// remake it if this changes.
export const appStoreId = "6827711718";
export const appStoreUrl = `https://apps.apple.com/app/avora-browser/id${appStoreId}`;
export const minimumIOS = "16.4";

export const screenshots = [
  "/shots/hero.png",
  "/shots/spaces.png",
  "/shots/personal.png",
  "/shots/preview.png",
  "/shots/mini.png",
  "/shots/intelligence-explain.png",
  "/shots/intelligence-studio.png",
];

// Cut out of the App Store screenshots in mobile/app-store.
export const mobileScreenshots = [
  "/shots/iphone-tabs.webp",
  "/shots/iphone-page.webp",
];
