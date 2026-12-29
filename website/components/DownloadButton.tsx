"use client";

import { useEffect, useState } from "react";
import { ArrowDownToLine, Check, Link, Mail, Send, Smartphone } from "lucide-react";
import { downloadUrl, minimumMacOS, sizeLabel, version } from "@/lib/release";
import { isIOS } from "@/lib/platform";
import { siteUrl } from "@/lib/site";
import {
  trackDownload,
  trackLinkSent,
  type DownloadPlacement,
} from "@/lib/analytics";
import { AppStoreButton } from "./AppStoreButton";

type Fit = "ok" | "ios" | "not-mac" | "intel";

// navigator.userAgentData is Chromium-only and missing from lib.dom.
type UserAgentData = {
  getHighEntropyValues(hints: string[]): Promise<{ architecture?: string }>;
};

async function detectFit(): Promise<Fit> {
  // First, because iPadOS reports itself as a Mac.
  if (isIOS()) return "ios";
  if (!/Macintosh/.test(navigator.userAgent)) return "not-mac";

  // Every Mac's user agent says Intel, so only this API can actually tell.
  // Browsers without it get the button and the requirements line.
  const data = (navigator as Navigator & { userAgentData?: UserAgentData })
    .userAgentData;
  const hints = await data?.getHighEntropyValues(["architecture"]);
  return hints?.architecture === "x86" ? "intel" : "ok";
}

const WARNINGS: Record<"not-mac" | "intel", string> = {
  "not-mac": "Avora is for Mac, iPhone and iPad. Send your Mac the link and download it there.",
  intel: "This Mac looks Intel-based. Avora needs Apple silicon for now.",
};

// The link a visitor sends to their Mac. The utm tags let the dashboard count
// the visits that come back through it.
const SEND_URL = `${siteUrl}/?utm_source=send-to-mac&utm_medium=self#download`;
const SEND_TITLE = "Avora for Mac";
const SEND_TEXT = "Download Avora, the Mac browser with vertical tabs and Spaces.";

export function DownloadButton({ placement }: { placement: DownloadPlacement }) {
  const [fit, setFit] = useState<Fit>("ok");

  useEffect(() => {
    detectFit().then(setFit, () => {});
  }, []);

  if (fit === "ios") {
    return (
      <div className="download">
        <AppStoreButton placement={placement} />
        <div className="also-mac">
          <p>Have a Mac? Avora runs there too.</p>
          <SendToMac placement={placement} secondary />
        </div>
      </div>
    );
  }

  return (
    <div className="download">
      {fit === "not-mac" ? (
        <SendToMac placement={placement} />
      ) : (
        <a
          className="download-button"
          href={downloadUrl}
          download
          onClick={() => trackDownload(placement, version)}
        >
          <ArrowDownToLine size={20} aria-hidden="true" />
          Download for Mac
        </a>
      )}
      <p className="download-meta">
        Version {version} · Apple silicon · macOS {minimumMacOS}+ · {sizeLabel}
      </p>
      {fit !== "ok" && (
        <p className="download-warning" role="status">
          {WARNINGS[fit]}
        </p>
      )}
      {fit === "not-mac" && (
        <a
          className="download-anyway"
          href={downloadUrl}
          download
          onClick={() => trackDownload(placement, version)}
        >
          Download the Mac app anyway
        </a>
      )}
      <a className="also-iphone" href="#iphone">
        <Smartphone size={16} aria-hidden="true" />
        Also free for iPhone and iPad
      </a>
    </div>
  );
}

// For anything but a Mac (on iPhone and iPad it comes second, after the App
// Store): the share sheet where there is one
// (AirDrop, Messages, Mail, Notes), otherwise copy the link or email it.
function SendToMac({
  placement,
  secondary = false,
}: {
  placement: DownloadPlacement;
  secondary?: boolean;
}) {
  const buttonClass = secondary ? "send-button" : "download-button";
  const [canShare, setCanShare] = useState(false);
  const [copied, setCopied] = useState(false);
  // Shown when the browser won't copy, as some in-app browsers refuse.
  const [showLink, setShowLink] = useState(false);

  useEffect(() => {
    setCanShare(
      typeof navigator.share === "function" &&
        (navigator.canShare?.({ url: SEND_URL }) ?? true),
    );
  }, []);

  async function share() {
    try {
      await navigator.share({ title: SEND_TITLE, text: SEND_TEXT, url: SEND_URL });
      trackLinkSent("share", placement);
    } catch {
      // Closing the share sheet rejects too; nothing was sent.
    }
  }

  async function copy() {
    try {
      await navigator.clipboard.writeText(SEND_URL);
      setCopied(true);
      trackLinkSent("copy", placement);
      setTimeout(() => setCopied(false), 2500);
    } catch {
      setShowLink(true);
    }
  }

  const mailto = `mailto:?subject=${encodeURIComponent(SEND_TITLE)}&body=${encodeURIComponent(
    `${SEND_TEXT}\n\n${SEND_URL}`,
  )}`;

  if (canShare) {
    return (
      <button type="button" className={buttonClass} onClick={share}>
        <Send size={20} aria-hidden="true" />
        Send the link to your Mac
      </button>
    );
  }

  return (
    <div className="send-to-mac">
      <button type="button" className={buttonClass} onClick={copy}>
        {copied ? (
          <Check size={20} aria-hidden="true" />
        ) : (
          <Link size={20} aria-hidden="true" />
        )}
        {copied ? "Link copied" : "Copy the link"}
      </button>
      <a
        className="send-email"
        href={mailto}
        onClick={() => trackLinkSent("email", placement)}
      >
        <Mail size={18} aria-hidden="true" />
        Email it to yourself
      </a>
      {showLink && (
        <input
          className="send-link-field"
          aria-label="Link to Avora's download page"
          readOnly
          value={SEND_URL}
          autoFocus
          onFocus={(event) => event.currentTarget.select()}
          onCopy={() => trackLinkSent("copy", placement)}
        />
      )}
    </div>
  );
}
