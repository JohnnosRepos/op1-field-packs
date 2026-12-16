// Writes digits.h: swiftc -O tools/gen_digits.swift -o /tmp/gen && /tmp/gen Inter-Light.otf 44 kDigits44 > digits.h (Inter 4.1, OFL).
import Foundation
import CoreText
import CoreGraphics
let args = CommandLine.arguments
let path = args[1], size = CGFloat(Double(args[2])!), name = args[3]
let desc = CTFontManagerCreateFontDescriptorsFromURL(URL(fileURLWithPath: path) as CFURL) as! [CTFontDescriptor]
let font = CTFontCreateWithFontDescriptor(desc[0], size, nil)
let chars = Array("+0123456789")
var data: [UInt8] = []
var rows: [String] = []
for ch in chars {
    var u = Array(String(ch).utf16); var g = [CGGlyph](repeating: 0, count: 1)
    CTFontGetGlyphsForCharacters(font, &u, &g, 1)
    var adv = CGSize.zero; CTFontGetAdvancesForGlyphs(font, .horizontal, &g, &adv, 1)
    let r = CTFontGetBoundingRectsForGlyphs(font, .horizontal, &g, nil, 1)
    let l = Int(floor(r.minX)), b = Int(floor(r.minY)), rr = Int(ceil(r.maxX)), t = Int(ceil(r.maxY))
    let w = rr - l, h = t - b
    let at = data.count
    let ctx = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w, space: CGColorSpaceCreateDeviceGray(), bitmapInfo: CGImageAlphaInfo.none.rawValue)!
    ctx.setFillColor(gray: 0, alpha: 1); ctx.fill(CGRect(x: 0, y: 0, width: w, height: h))
    ctx.setFillColor(gray: 1, alpha: 1); ctx.setShouldAntialias(true)
    var pos = CGPoint(x: -CGFloat(l), y: -CGFloat(b))
    CTFontDrawGlyphs(font, &g, &pos, 1, ctx)
    let p = ctx.data!.bindMemory(to: UInt8.self, capacity: w * h)
    for y in 0..<h { for x in 0..<w { data.append(p[y * w + x]) } }   // CG rows run top down in memory
    rows.append("    {\(at), \(w), \(h), \(l), \(-t), \(Int((adv.width * 16).rounded()))},   // '\(ch)'")
}
var out = "// Written from Inter (rsms.me/inter, SIL Open Font Licence 1.1) at \(Int(size)) px by a Swift CoreText script; do not edit by hand.\n"
out += "// '+' and the digits: each glyph's cover rows (0..255), its box from the baseline, its advance in sixteenths of a pixel.\n#pragma once\nnamespace big {\n"
out += "struct Glyph { unsigned short at; unsigned char w, h; signed char x, y; unsigned short adv16; };\n"
out += "const unsigned char \(name)Data[\(data.count)] = {\n"
for i in stride(from: 0, to: data.count, by: 24) { out += "    " + data[i..<min(i+24, data.count)].map { String($0) }.joined(separator: ", ") + ",\n" }
out += "};\nconst Glyph \(name)Glyphs[11] = {   // '+', then '0'..'9'\n" + rows.joined(separator: "\n") + "\n};\n}\n"
print(out, terminator: "")
