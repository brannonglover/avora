// Draws the disk image's volume icon: macOS's own removable-drive icon with
// Avora's icon on its top face, so the mounted DMG looks like a drive rather
// than a second copy of the app.
//
//   swift volume-icon.swift <drive.icns> <logo.png> <out.icns>
//
// The drive artwork is Apple's and stays out of the repository; package-dmg.sh
// reads it from the packaging Mac each time.

import AppKit
import CoreImage

let args = CommandLine.arguments
guard args.count == 4 else {
  FileHandle.standardError.write("usage: volume-icon.swift <drive.icns> <logo.png> <out.icns>\n".data(using: .utf8)!)
  exit(2)
}
let (driveURL, logoURL, outURL) = (
  URL(fileURLWithPath: args[1]), URL(fileURLWithPath: args[2]), URL(fileURLWithPath: args[3])
)

func fail(_ message: String) -> Never {
  FileHandle.standardError.write("\(message)\n".data(using: .utf8)!)
  exit(1)
}

// The 1024-pixel representation of an image file.
func cgImage(_ url: URL) -> CGImage {
  guard let image = NSImage(contentsOf: url) else { fail("Can't read \(url.path)") }
  var rect = CGRect(x: 0, y: 0, width: 1024, height: 1024)
  guard let cg = image.cgImage(forProposedRect: &rect, context: nil, hints: nil) else {
    fail("Can't decode \(url.path)")
  }
  return cg
}

let size = 1024
let drive = cgImage(driveURL)
let logo = cgImage(logoURL)

// Where the logo sits on the drive's top face, in the 1024-pixel canvas with
// its origin at the bottom left, as Core Graphics draws. The face narrows a
// little toward the back, so the logo's top edge is pulled in to match.
let logoSide: CGFloat = 430
let center = CGPoint(x: 512, y: 585)
let inset: CGFloat = logoSide * 0.035
let bottomLeft = CGPoint(x: center.x - logoSide / 2, y: center.y - logoSide / 2)
let bottomRight = CGPoint(x: center.x + logoSide / 2, y: center.y - logoSide / 2)
let topLeft = CGPoint(x: center.x - logoSide / 2 + inset, y: center.y + logoSide / 2)
let topRight = CGPoint(x: center.x + logoSide / 2 - inset, y: center.y + logoSide / 2)

let scaledLogo = CIImage(cgImage: logo).transformed(
  by: CGAffineTransform(scaleX: logoSide / CGFloat(logo.width), y: logoSide / CGFloat(logo.height)))
let perspective = CIFilter(name: "CIPerspectiveTransform")!
perspective.setValue(scaledLogo, forKey: kCIInputImageKey)
perspective.setValue(CIVector(cgPoint: topLeft), forKey: "inputTopLeft")
perspective.setValue(CIVector(cgPoint: topRight), forKey: "inputTopRight")
perspective.setValue(CIVector(cgPoint: bottomLeft), forKey: "inputBottomLeft")
perspective.setValue(CIVector(cgPoint: bottomRight), forKey: "inputBottomRight")
let ciContext = CIContext()
guard let tilted = perspective.outputImage,
  let tiltedLogo = ciContext.createCGImage(tilted, from: tilted.extent)
else { fail("Couldn't tilt the logo") }

let colorSpace = CGColorSpace(name: CGColorSpace.sRGB)!
func context(_ side: Int) -> CGContext {
  CGContext(
    data: nil, width: side, height: side, bitsPerComponent: 8, bytesPerRow: 0, space: colorSpace,
    bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
}

let canvas = context(size)
canvas.interpolationQuality = .high
canvas.draw(drive, in: CGRect(x: 0, y: 0, width: size, height: size))
canvas.setShadow(
  offset: CGSize(width: 0, height: -6), blur: 14, color: CGColor(gray: 0, alpha: 0.28))
canvas.draw(tiltedLogo, in: tilted.extent)
let composed = canvas.makeImage()!

// An .iconset at every size Finder asks for, then iconutil packs it.
let iconset = FileManager.default.temporaryDirectory
  .appendingPathComponent("avora-volume-\(ProcessInfo.processInfo.processIdentifier).iconset")
try? FileManager.default.removeItem(at: iconset)
try! FileManager.default.createDirectory(at: iconset, withIntermediateDirectories: true)

for points in [16, 32, 128, 256, 512] {
  for scale in [1, 2] {
    let side = points * scale
    let small = context(side)
    small.interpolationQuality = .high
    small.draw(composed, in: CGRect(x: 0, y: 0, width: side, height: side))
    let name = scale == 1 ? "icon_\(points)x\(points).png" : "icon_\(points)x\(points)@2x.png"
    let rep = NSBitmapImageRep(cgImage: small.makeImage()!)
    try! rep.representation(using: .png, properties: [:])!.write(to: iconset.appendingPathComponent(name))
  }
}

let iconutil = Process()
iconutil.executableURL = URL(fileURLWithPath: "/usr/bin/iconutil")
iconutil.arguments = ["-c", "icns", "-o", outURL.path, iconset.path]
try! iconutil.run()
iconutil.waitUntilExit()
try? FileManager.default.removeItem(at: iconset)
guard iconutil.terminationStatus == 0 else { fail("iconutil failed") }
