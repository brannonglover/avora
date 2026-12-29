"use client";

import { Smartphone } from "lucide-react";
import { trackAppStore, type AppStorePlacement } from "@/lib/analytics";
import { appStoreUrl, minimumIOS } from "@/lib/site";

export function AppStoreButton({ placement }: { placement: AppStorePlacement }) {
  return (
    <>
      <a
        className="download-button"
        href={appStoreUrl}
        onClick={() => trackAppStore(placement)}
      >
        <Smartphone size={20} aria-hidden="true" />
        Get it on the App Store
      </a>
      <p className="download-meta">
        Free · iPhone and iPad · iOS or iPadOS {minimumIOS}+
      </p>
    </>
  );
}
