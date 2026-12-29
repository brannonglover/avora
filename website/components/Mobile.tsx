import Image from "next/image";
import { Hand, Layers, RefreshCw, Search, type LucideIcon } from "lucide-react";
import { AppStoreButton } from "./AppStoreButton";

// Each of these describes what the iPhone app does today, as its App Store
// listing (mobile/app-store/listing.md) does; keep the two in step.
const POINTS: { icon: LucideIcon; title: string; body: string }[] = [
  {
    icon: RefreshCw,
    title: "In step with your Mac",
    body: "Sign in on both, and a tab you open on your phone is waiting on your Mac. Without an account, everything stays on your phone.",
  },
  {
    icon: Layers,
    title: "The same Spaces",
    body: "Each Space has its own Favorites, pinned tabs and Today list. Clear Today in one tap when you're done.",
  },
  {
    icon: Hand,
    title: "Made for one hand",
    body: "The address bar sits at the bottom. Swipe it sideways to change tabs, or up to see them all.",
  },
  {
    icon: Search,
    title: "Any tab in a few letters",
    body: "Quick Nav searches the web and your open tabs together, so you don't open the same page twice.",
  },
];

export function Mobile() {
  return (
    <section id="iphone" className="section mobile">
      <div className="mobile-intro">
        <header>
          <p className="eyebrow">New: iPhone and iPad</p>
          <h2>Your tabs, now in your pocket.</h2>
          <p className="lede">
            Avora is on the App Store, with the same Spaces, Favorites, pinned
            tabs and Today you have on your Mac.
          </p>
          <div className="mobile-get">
            <div>
              <AppStoreButton placement="iphone-section" />
            </div>
            <div className="mobile-qr">
              {/* Links to appStoreUrl in lib/site.ts. */}
              <Image
                src="/app-store-qr.svg"
                alt="QR code for Avora on the App Store"
                width={96}
                height={96}
                unoptimized
              />
              <p>Or scan with your iPhone&apos;s camera</p>
            </div>
          </div>
        </header>

        <div className="phones">
          <Image
            className="phone phone-back"
            src="/shots/iphone-page.webp"
            alt="Avora on iPhone showing NASA's James Webb Space Telescope page, with the address bar, Space button and New Tab button at the bottom."
            width={905}
            height={1934}
            sizes="(max-width: 900px) 45vw, 260px"
          />
          <Image
            className="phone phone-front"
            src="/shots/iphone-tabs.webp"
            alt="Avora's tab switcher on iPhone in the Personal Space, with Favorites, pinned tabs and today's tabs."
            width={905}
            height={1934}
            sizes="(max-width: 900px) 50vw, 290px"
          />
        </div>
      </div>

      <ul className="also mobile-points">
        {POINTS.map(({ icon: Icon, title, body }) => (
          <li key={title}>
            <Icon size={18} aria-hidden="true" />
            <h3>{title}</h3>
            <p>{body}</p>
          </li>
        ))}
      </ul>
    </section>
  );
}
