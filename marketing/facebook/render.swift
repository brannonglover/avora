// Renders an HTML page to a PNG with WebKit (no Chrome needed).
// Usage: swift marketing/facebook/render.swift <file.html#variant> <out.png> [width] [height]
import AppKit
import WebKit

let args = CommandLine.arguments
guard args.count >= 3 else { print("usage: render.swift <page.html#variant> <out.png> [w] [h]"); exit(1) }
let parts = args[1].split(separator: "#", maxSplits: 1).map(String.init)
let fileURL = URL(fileURLWithPath: parts[0]).standardizedFileURL
var comps = URLComponents(url: fileURL, resolvingAgainstBaseURL: false)!
if parts.count > 1 { comps.fragment = parts[1] }
let out = URL(fileURLWithPath: args[2])
let w = args.count > 3 ? Int(args[3])! : 1080
let h = args.count > 4 ? Int(args[4])! : 1080
let frame = NSRect(x: 0, y: 0, width: w, height: h)

final class Renderer: NSObject, WKNavigationDelegate {
  func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) {
    // Give web fonts and images time to load before taking the picture.
    DispatchQueue.main.asyncAfter(deadline: .now() + 3) {
      webView.takeSnapshot(with: nil) { image, error in
        // Draw into a bitmap of exactly w x h, whatever the display's scale.
        guard let image, let rep = NSBitmapImageRep(
          bitmapDataPlanes: nil, pixelsWide: w, pixelsHigh: h, bitsPerSample: 8,
          samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
          colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0) else {
          print("snapshot failed: \(String(describing: error))"); exit(1)
        }
        NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
        NSGraphicsContext.current!.imageInterpolation = .high
        image.draw(in: frame)
        try! rep.representation(using: .png, properties: [:])!.write(to: out)
        print("wrote \(out.path) \(w)x\(h)")
        exit(0)
      }
    }
  }
}

let app = NSApplication.shared
let renderer = Renderer()
let window = NSWindow(contentRect: frame, styleMask: [.borderless], backing: .buffered, defer: false)
let view = WKWebView(frame: frame)
view.navigationDelegate = renderer
window.contentView = view
// The pages use screenshots from website/ and mobile/, so allow the whole repo.
let repo = fileURL.deletingLastPathComponent().deletingLastPathComponent().deletingLastPathComponent()
view.loadFileURL(comps.url!, allowingReadAccessTo: repo)
app.run()
