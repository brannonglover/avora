import type { MetadataRoute } from "next";
import { publishedReleases } from "@/lib/release";
import { mobileScreenshots, screenshots, siteUrl } from "@/lib/site";

export default function sitemap(): MetadataRoute.Sitemap {
  return [
    {
      url: siteUrl,
      images: [...screenshots, ...mobileScreenshots].map((path) => `${siteUrl}${path}`),
    },
    {
      url: `${siteUrl}/releases`,
      lastModified: publishedReleases[0].publishedAt ?? undefined,
    },
    { url: `${siteUrl}/support` },
    { url: `${siteUrl}/privacy` },
  ];
}
