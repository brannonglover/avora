// Copyright 2026 Avora. All rights reserved.

#ifndef CHROME_BROWSER_UI_WEBUI_AVORA_WELCOME_AVORA_WELCOME_PAGE_H_
#define CHROME_BROWSER_UI_WEBUI_AVORA_WELCOME_AVORA_WELCOME_PAGE_H_

// chrome://avora-welcome is served from this compiled-in string.  It is the
// tab a new profile opens on first run, in place of the New Tab Page, and
// what Help > Tips & Tricks opens.
//
// The page is static: no script, so WebUI's default CSP has nothing to block,
// and inline <style> is allowed by it.  All motion is CSS and stops under
// prefers-reduced-motion.  The logo is inline SVG rather than an <img>, which
// keeps it clear of img-src.
//
// Every tip describes what the browser does today.  Keep them in step with
// it: the shortcut, menu and context-menu names here are the ones in
// chrome/browser/ui/cocoa/main_menu_builder.mm, avora_spaces_bar_view.cc,
// avora_pinned_section_view.cc, tab_menu_model.cc,
// avora_quick_nav_commands.cc and avora_live_folder_service.h.
namespace avora_welcome {

inline constexpr char kIndexHtml[] = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Welcome to Avora</title>
<style>
  :root {
    color-scheme: light dark;
    --bg: #f7f5ff; --card: rgb(255 255 255 / 0.78); --fg: #17152b; --muted: #5d5a75;
    --line: rgb(23 21 43 / 0.08); --link: #4b55f0;
    --key: #ffffff; --key-edge: #c9c6e4;
    --indigo: #5b6bff; --mint: #2ccf9f; --pink: #f0549f; --sun: #ffb347; --violet: #a66bff;
    --aurora: linear-gradient(90deg, #5b6bff, #3fd8b0, #ff7ccb, #ffb347, #5b6bff);
    --blob-a: rgb(91 107 255 / 0.30); --blob-b: rgb(124 243 208 / 0.30);
    --blob-c: rgb(255 124 203 / 0.28);
    --shadow: 0 1px 2px rgb(23 21 43 / 0.04), 0 10px 30px -12px rgb(60 50 140 / 0.25);
  }
  @media (prefers-color-scheme: dark) {
    :root {
      --bg: #0b0a16; --card: rgb(28 26 48 / 0.72); --fg: #f1efff; --muted: #a9a6c6;
      --line: rgb(241 239 255 / 0.09); --link: #9aa6ff;
      --key: #2b2848; --key-edge: #14122a;
      --mint: #7cf3d0; --pink: #ff7ccb;
      --blob-a: rgb(91 107 255 / 0.32); --blob-b: rgb(124 243 208 / 0.20);
      --blob-c: rgb(255 124 203 / 0.24);
      --shadow: 0 1px 2px rgb(0 0 0 / 0.3), 0 16px 40px -16px rgb(0 0 0 / 0.7);
    }
  }
  * { box-sizing: border-box; }
  html { scroll-behavior: smooth; }
  body {
    margin: 0; background: var(--bg); color: var(--fg); overflow-x: hidden;
    font: 15px/1.55 -apple-system, BlinkMacSystemFont, "SF Pro Text", system-ui, sans-serif;
    -webkit-font-smoothing: antialiased;
  }

  /* Aurora: three soft blobs drifting behind everything. */
  .sky { position: fixed; inset: 0; z-index: -1; overflow: hidden; pointer-events: none; }
  .sky span { position: absolute; width: 60vmax; height: 60vmax; border-radius: 50%;
              filter: blur(70px); animation: drift 22s ease-in-out infinite alternate; }
  .sky span:nth-child(1) { background: var(--blob-a); top: -30vmax; left: -15vmax; }
  .sky span:nth-child(2) { background: var(--blob-b); top: -25vmax; right: -20vmax;
                           animation-duration: 27s; animation-delay: -6s; }
  .sky span:nth-child(3) { background: var(--blob-c); top: 35vh; left: 25vw;
                           animation-duration: 31s; animation-delay: -12s; }
  @keyframes drift {
    0%   { transform: translate(0, 0) scale(1); }
    50%  { transform: translate(8vmax, 6vmax) scale(1.12); }
    100% { transform: translate(-6vmax, 10vmax) scale(0.95); }
  }

  main { max-width: 980px; margin: 0 auto; padding: 64px 24px 72px; }
  a { color: var(--link); text-decoration: none; font-weight: 600; }
  a:hover { text-decoration: underline; text-underline-offset: 3px; }
  a:focus-visible { outline: 2px solid var(--link); outline-offset: 3px; border-radius: 6px; }

  /* Hero */
  header { text-align: center; margin-bottom: 56px; }
  .logo { width: 96px; height: 96px; display: block; margin: 0 auto 22px;
          animation: bob 5s ease-in-out infinite;
          filter: drop-shadow(0 14px 28px rgb(91 107 255 / 0.45)); }
  @keyframes bob {
    0%, 100% { transform: translateY(0) rotate(-3deg); }
    50%      { transform: translateY(-10px) rotate(3deg); }
  }
  .hello { display: inline-flex; align-items: center; gap: 8px; padding: 6px 14px;
           border-radius: 999px; background: var(--card); border: 1px solid var(--line);
           box-shadow: var(--shadow); font-weight: 600; font-size: 14px; margin-bottom: 18px;
           backdrop-filter: blur(12px); }
  .wave { display: inline-block; transform-origin: 70% 70%; animation: wave 2.6s ease-in-out infinite; }
  @keyframes wave {
    0%, 60%, 100% { transform: rotate(0); }
    10%, 30% { transform: rotate(16deg); }
    20%      { transform: rotate(-8deg); }
    40%      { transform: rotate(-4deg); }
    50%      { transform: rotate(10deg); }
  }
  h1 { font-size: clamp(40px, 7vw, 64px); line-height: 1.02; font-weight: 800;
       letter-spacing: -0.035em; margin: 0; }
  h1 .shine { background: var(--aurora); background-size: 300% 100%;
              -webkit-background-clip: text; background-clip: text; color: transparent;
              animation: shine 8s linear infinite; }
  @keyframes shine { to { background-position: 300% 0; } }
  .lede { color: var(--muted); font-size: 18px; max-width: 540px; margin: 16px auto 0; }
  .jump { display: flex; gap: 10px; justify-content: center; flex-wrap: wrap; margin-top: 26px; }
  .jump a { padding: 9px 18px; border-radius: 999px; color: var(--fg); background: var(--card);
            border: 1px solid var(--line); box-shadow: var(--shadow); backdrop-filter: blur(12px);
            transition: transform .2s cubic-bezier(.3,1.6,.6,1), background .2s; }
  .jump a:hover { transform: translateY(-3px) rotate(-1.5deg); text-decoration: none; }
  .jump a:nth-child(2):hover { transform: translateY(-3px) rotate(1.5deg); }

  /* Section titles */
  section { margin-top: 64px; scroll-margin-top: 24px; }
  h2 { font-size: 28px; font-weight: 800; letter-spacing: -0.02em; margin: 0 0 6px; }
  .sub { color: var(--muted); margin: 0 0 22px; }

  .glass { background: var(--card); border: 1px solid var(--line); border-radius: 22px;
           box-shadow: var(--shadow); backdrop-filter: blur(16px); }

  /* How it works */
  .cards { display: grid; grid-template-columns: repeat(auto-fit, minmax(270px, 1fr)); gap: 18px; }
  .card { padding: 24px; transition: transform .35s cubic-bezier(.3,1.5,.5,1);
          animation: rise .7s cubic-bezier(.2,.9,.3,1.2) both; }
  .card:nth-child(2) { animation-delay: .08s; }
  .card:nth-child(3) { animation-delay: .16s; }
  .card:hover { transform: translateY(-6px) rotate(-1deg); }
  .card:nth-child(2):hover { transform: translateY(-6px) rotate(1deg); }
  .card h3 { font-size: 19px; margin: 16px 0 6px; letter-spacing: -0.01em; }
  .card p { margin: 0; color: var(--muted); }
  .card b { color: var(--fg); }
  .tile { width: 52px; height: 52px; border-radius: 16px; display: grid; place-items: center;
          color: #fff; background: linear-gradient(135deg, var(--c1), var(--c2));
          box-shadow: 0 10px 22px -8px var(--c1); }
  .tile svg { width: 26px; height: 26px; }
  .card:hover .tile { animation: wiggle .5s ease-in-out; }
  @keyframes wiggle {
    0%, 100% { transform: rotate(0); } 25% { transform: rotate(-10deg) scale(1.08); }
    75% { transform: rotate(8deg) scale(1.08); }
  }
  @keyframes rise { from { opacity: 0; transform: translateY(18px) scale(.97); } }

  /* Tips */
  .tips { list-style: none; margin: 0; padding: 0; display: grid;
          grid-template-columns: repeat(auto-fill, minmax(280px, 1fr)); gap: 16px; }
  .tip { position: relative; padding: 20px 20px 18px; overflow: hidden;
         transition: transform .35s cubic-bezier(.3,1.5,.5,1), box-shadow .3s; }
  .tip::before { content: ""; position: absolute; inset: 0 0 auto 0; height: 4px;
                 background: linear-gradient(90deg, var(--c1), var(--c2)); }
  .tip::after { content: ""; position: absolute; width: 140px; height: 140px; right: -50px;
                top: -60px; border-radius: 50%; background: var(--c1); opacity: .10;
                transition: transform .5s ease; }
  .tip:hover { transform: translateY(-5px) rotate(var(--tilt, -0.8deg)); }
  .tip:hover::after { transform: scale(1.6); }
  .tip:nth-child(even) { --tilt: 0.8deg; }
  .tip:nth-child(5n+1) { --c1: #5b6bff; --c2: #a66bff; }
  .tip:nth-child(5n+2) { --c1: #2ccf9f; --c2: #5bd8ff; }
  .tip:nth-child(5n+3) { --c1: #f0549f; --c2: #ffb347; }
  .tip:nth-child(5n+4) { --c1: #ff9f43; --c2: #ffd36b; }
  .tip:nth-child(5n+5) { --c1: #a66bff; --c2: #f0549f; }
  .tip .num { position: absolute; top: 16px; right: 18px; font: 800 13px/1 ui-monospace, "SF Mono", monospace;
              color: var(--c1); opacity: .8; }
  .tip .keys { display: flex; align-items: center; gap: 6px; flex-wrap: wrap;
               min-height: 38px; margin-bottom: 12px; }
  .tip h3 { font-size: 16px; margin: 0 0 4px; }
  .tip p { margin: 0; color: var(--muted); }
  .tip p b { color: var(--fg); font-weight: 600; }
  kbd { display: inline-grid; place-items: center; min-width: 34px; height: 34px; padding: 0 9px;
        font: 700 15px/1 -apple-system, BlinkMacSystemFont, system-ui, sans-serif;
        color: var(--fg); background: var(--key); border: 1px solid var(--line);
        border-radius: 9px; box-shadow: 0 4px 0 var(--key-edge), 0 6px 12px -6px rgb(0 0 0 / .35);
        transform: translateY(-2px); transition: transform .1s, box-shadow .1s; }
  .tip:hover .keys kbd:last-of-type { transform: translateY(1px); box-shadow: 0 1px 0 var(--key-edge); }
  .tip p kbd { min-width: 24px; height: 24px; font-size: 12px; padding: 0 6px; border-radius: 6px;
               box-shadow: 0 2px 0 var(--key-edge); transform: none; vertical-align: 1px; }
  .plus { color: var(--muted); font-weight: 700; }
  .e { display: inline-block; margin-right: 7px; }
  .gesture .e { margin-right: 0; }
  .gesture { display: inline-flex; align-items: center; gap: 8px; padding: 7px 12px;
             border-radius: 999px; font-weight: 700; font-size: 13px; color: #fff;
             background: linear-gradient(135deg, var(--c1), var(--c2)); }

  /* Make it yours */
  .two { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); gap: 18px; }
  .panel { padding: 24px; }
  .panel h3 { font-size: 19px; margin: 0 0 10px; display: flex; align-items: center; gap: 10px; }
  .panel .emoji { font-size: 26px; line-height: 1; }
  .panel ul { margin: 0; padding: 0; list-style: none; color: var(--muted); }
  .panel li { margin: 10px 0 0; padding-left: 24px; position: relative; }
  .panel li::before { content: ""; position: absolute; left: 4px; top: 8px; width: 9px; height: 9px;
                      border-radius: 3px; transform: rotate(45deg);
                      background: linear-gradient(135deg, var(--indigo), var(--pink)); }
  .panel li b { color: var(--fg); font-weight: 600; }

  footer { margin-top: 72px; text-align: center; color: var(--muted); font-size: 14px; }
  footer nav { display: flex; gap: 10px; justify-content: center; flex-wrap: wrap; margin-bottom: 18px; }
  footer nav a { padding: 8px 16px; border-radius: 999px; background: var(--card);
                 border: 1px solid var(--line); }
  footer .bye { font-size: 16px; color: var(--fg); font-weight: 600; margin-bottom: 4px; }
  footer code { font: 13px ui-monospace, "SF Mono", monospace; }

  @media (max-width: 560px) {
    main { padding: 40px 16px 56px; }
    .lede { font-size: 16px; }
    h2 { font-size: 24px; }
  }
  @media (prefers-reduced-motion: reduce) {
    *, *::before, *::after { animation: none !important; transition: none !important; }
    html { scroll-behavior: auto; }
  }
</style>
</head>
<body>
<div class="sky" aria-hidden="true"><span></span><span></span><span></span></div>
<main>
  <header>
    <svg class="logo" viewBox="0 0 1024 1024" aria-hidden="true">
      <defs>
        <linearGradient id="bg" x1="0" y1="0" x2="1024" y2="1024" gradientUnits="userSpaceOnUse">
          <stop offset="0" stop-color="#1B1740"/><stop offset="1" stop-color="#08070F"/>
        </linearGradient>
        <radialGradient id="glow" cx="50%" cy="38%" r="60%">
          <stop offset="0" stop-color="#3A2E6E" stop-opacity="0.9"/>
          <stop offset="100%" stop-color="#08070F" stop-opacity="0"/>
        </radialGradient>
        <linearGradient id="mark" x1="150" y1="845" x2="874" y2="845" gradientUnits="userSpaceOnUse">
          <stop offset="0" stop-color="#5B6BFF"/><stop offset="0.5" stop-color="#7CF3D0"/>
          <stop offset="1" stop-color="#FF7CCB"/>
        </linearGradient>
      </defs>
      <rect width="1024" height="1024" rx="225" fill="url(#bg)"/>
      <rect width="1024" height="1024" rx="225" fill="url(#glow)"/>
      <path fill-rule="evenodd" fill="url(#mark)"
        d="M500,166 Q512,150 524,166 L858,845 L717,845 L653,704 L371,704 L307,845 L166,845 Z
           M512,358 L614,602 L410,602 Z"/>
    </svg>
    <div class="hello"><span class="wave" aria-hidden="true">&#128075;</span> Hey there, glad you&rsquo;re here</div>
    <h1>Welcome to <span class="shine">Avora</span></h1>
    <p class="lede">A place for every tab. Take two minutes to see how it works &mdash;
      there are a few tricks in here you&rsquo;ll use every day.</p>
    <nav class="jump" aria-label="On this page">
      <a href="#basics"><span class="e" aria-hidden="true">&#129517;</span>The basics</a>
      <a href="#tips"><span class="e" aria-hidden="true">&#9889;</span>Tips &amp; tricks</a>
      <a href="#setup"><span class="e" aria-hidden="true">&#127912;</span>Make it yours</a>
    </nav>
  </header>

  <section id="basics" aria-labelledby="basics-h">
    <h2 id="basics-h">How Avora works</h2>
    <p class="sub">Three ideas, and you&rsquo;re most of the way there.</p>
    <div class="cards">
      <div class="card glass" style="--c1: #5b6bff; --c2: #a66bff">
        <div class="tile">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"
               stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
            <path d="m12.83 2.18a2 2 0 0 0-1.66 0L2.6 6.08a1 1 0 0 0 0 1.83l8.58 3.91a2 2 0 0 0 1.66 0l8.58-3.9a1 1 0 0 0 0-1.83Z"/>
            <path d="m22 17.65-9.17 4.16a2 2 0 0 1-1.66 0L2 17.65"/><path d="m22 12.65-9.17 4.16a2 2 0 0 1-1.66 0L2 12.65"/>
          </svg>
        </div>
        <h3>Spaces for every side of you</h3>
        <p>Each Space has its own tabs, Favorites, colour, <b>and its own cookies and
          sign-ins</b>. Keep Work and Personal apart, or stay signed in to two accounts
          on the same site, one Space each.</p>
      </div>
      <div class="card glass" style="--c1: #2ccf9f; --c2: #5bd8ff">
        <div class="tile">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"
               stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
            <rect width="18" height="18" x="3" y="3" rx="2"/><path d="M9 3v18"/>
          </svg>
        </div>
        <h3>Tabs live down the side</h3>
        <p><b>Favorites</b> sit at the top, <b>pinned</b> pages below them, and
          <b>Today</b> holds what you&rsquo;re working on now. Today&rsquo;s tabs come
          back after a quit, a crash or a closed window.</p>
      </div>
      <div class="card glass" style="--c1: #f0549f; --c2: #ffb347">
        <div class="tile">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"
               stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
            <rect width="20" height="14" x="2" y="3" rx="2"/><rect width="10" height="8" x="10" y="11" rx="1.5"/>
          </svg>
        </div>
        <h3>Peek, don&rsquo;t pile up</h3>
        <p>A link that would open a new tab opens in a <b>preview card</b> over your
          page. Close it to carry on, or expand it into a real tab. Links from other
          apps land in a little <b>mini window</b> of their own.</p>
      </div>
    </div>
  </section>

  <section id="tips" aria-labelledby="tips-h">
    <h2 id="tips-h">Tips &amp; tricks</h2>
    <p class="sub">Little things that make Avora feel fast. Try one now!</p>
    <ul class="tips">
      <li class="tip glass">
        <span class="num">01</span>
        <div class="keys"><kbd>&#8984;</kbd><span class="plus">+</span><kbd>T</kbd></div>
        <h3>Search or go anywhere</h3>
        <p>Type a search or an address, or pick a Favorite. <kbd>&#8984;</kbd> <kbd>L</kbd>
          does the same for the tab you&rsquo;re on.</p>
      </li>
      <li class="tip glass">
        <span class="num">02</span>
        <div class="keys"><kbd>&#8984;</kbd><span class="plus">+</span><kbd>T</kbd>
          <span class="plus">&rarr;</span><span class="gesture">&ldquo;clear&rdquo;</span></div>
        <h3>Clear one site, not everything</h3>
        <p><b>Clear Cache</b> or <b>Clear Cookies</b> for just the site you&rsquo;re on:
          start typing the command and press Return.</p>
      </li>
      <li class="tip glass">
        <span class="num">03</span>
        <div class="keys"><kbd>&#8984;</kbd><span class="plus">+</span><kbd>S</kbd></div>
        <h3>Hide the sidebar</h3>
        <p>Let the page fill the whole window. Press it again to bring the sidebar
          back.</p>
      </li>
      <li class="tip glass">
        <span class="num">04</span>
        <div class="keys"><kbd>&#8984;</kbd><span class="plus">+</span><kbd>&#8679;</kbd><span class="plus">+</span><kbd>C</kbd></div>
        <h3>Copy the page&rsquo;s address</h3>
        <p>Grab the link to share without touching the address bar.</p>
      </li>
      <li class="tip glass">
        <span class="num">05</span>
        <div class="keys"><span class="gesture"><span class="e" aria-hidden="true">&#128070;</span>Two-finger swipe</span></div>
        <h3>Switch Spaces</h3>
        <p>Swipe sideways on the trackpad over the sidebar to flip between
          Spaces.</p>
      </li>
      <li class="tip glass">
        <span class="num">06</span>
        <div class="keys"><span class="gesture"><span class="e" aria-hidden="true">&#127912;</span>Click your Space</span></div>
        <h3>Give it a look</h3>
        <p>Click the Space you&rsquo;re in to <b>rename it or change its icon and
          colour</b>. Right-click it for <b>Theme Studio</b> to paint the whole window.</p>
      </li>
      <li class="tip glass">
        <span class="num">07</span>
        <div class="keys"><span class="gesture"><span class="e" aria-hidden="true">&#128450;&#65039;</span>Right-click a tab</span></div>
        <h3>Two pages at once</h3>
        <p><b>Open Side by Side With</b> another of today&rsquo;s tabs, or <b>Move Tab
          to Space</b> to file it somewhere else.</p>
      </li>
      <li class="tip glass">
        <span class="num">08</span>
        <div class="keys"><span class="gesture"><span class="e" aria-hidden="true">&#128025;</span>Visit github.com</span></div>
        <h3>Pull requests, on tap</h3>
        <p>A <b>Pull Requests Live Folder</b> appears in the sidebar and fills itself
          using the GitHub account signed in to that Space.</p>
      </li>
      <li class="tip glass">
        <span class="num">09</span>
        <div class="keys"><span class="gesture"><span class="e" aria-hidden="true">&#10024;</span>DevTools &rarr; Intelligence</span></div>
        <h3>Ask why a page looks that way</h3>
        <p>Select an element and Intelligence explains its size, position and
          stacking, then lets you try changes in <b>Studio</b>.</p>
      </li>
    </ul>
  </section>

  <section id="setup" aria-labelledby="setup-h">
    <h2 id="setup-h">Make it yours</h2>
    <p class="sub">Bring your old browser along and get set up in a minute.</p>
    <div class="two">
      <div class="panel glass">
        <h3><span class="emoji" aria-hidden="true">&#128230;</span> Bring your stuff</h3>
        <ul>
          <li>Coming from Arc? <b>File &rarr; Import Spaces &amp; Pins from Arc&hellip;</b></li>
          <li>Bookmarks from Chrome, Safari, Firefox and others: right-click the
            pinned area of the sidebar and choose <b>Import Bookmarks&hellip;</b></li>
        </ul>
      </div>
      <div class="panel glass">
        <h3><span class="emoji" aria-hidden="true">&#128640;</span> Set things up</h3>
        <ul>
          <li><b>Avora &rarr; Make Avora Your Default Browser</b> so links from other
            apps open here.</li>
          <li>Sign in to an Avora account in <a href="chrome://avora-settings/#account">Avora
            Settings</a> to sync Spaces and tabs with your other devices, including
            Avora on iPhone.</li>
        </ul>
      </div>
    </div>
  </section>

  <footer>
    <nav>
      <a href="chrome://avora-settings"><span class="e" aria-hidden="true">&#9881;&#65039;</span>Avora Settings</a>
      <a href="https://www.avorabrowser.com/releases"><span class="e" aria-hidden="true">&#127881;</span>What&rsquo;s new</a>
      <a href="https://www.avorabrowser.com/support"><span class="e" aria-hidden="true">&#128172;</span>Help &amp; support</a>
    </nav>
    <div class="bye">Have fun out there &#10024;</div>
    Find this page again any time under <b>Help &rarr; Tips &amp; Tricks</b>
  </footer>
</main>
</body>
</html>
)HTML";

}  // namespace avora_welcome

#endif  // CHROME_BROWSER_UI_WEBUI_AVORA_WELCOME_AVORA_WELCOME_PAGE_H_
