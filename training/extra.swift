import AppKit
import CoreText
import Foundation
let provider = CGDataProvider(url: URL(fileURLWithPath:"build/GnuMICR.ttf") as CFURL)!
let font = CTFontCreateWithGraphicsFont(CGFont(provider)!, 160, nil, nil)
for d in 0...9 {
 var scalar=UniChar(48+d), glyph=CGGlyph()
 precondition(CTFontGetGlyphsForCharacters(font,&scalar,&glyph,1))
 let path=CTFontCreatePathForGlyph(font,glyph,nil)!
 let box=path.boundingBoxOfPath
 let h=84,w=Int((84*box.width/box.height).rounded())
 let ctx=CGContext(data:nil,width:w,height:h,bitsPerComponent:8,bytesPerRow:w,space:CGColorSpaceCreateDeviceGray(),bitmapInfo:0)!
 ctx.setFillColor(gray:1,alpha:1);ctx.fill(CGRect(x:0,y:0,width:w,height:h))
 ctx.scaleBy(x:CGFloat(w)/box.width,y:CGFloat(h)/box.height)
 ctx.translateBy(x:-box.minX,y:-box.minY)
 ctx.setFillColor(gray:0,alpha:1);ctx.addPath(path);ctx.fillPath()
 var data=Data("\(w) \(h)\n".utf8)
 data.append(ctx.data!.assumingMemoryBound(to:UInt8.self),count:w*h)
 try! data.write(to:URL(fileURLWithPath:"build/bench/\(10+d).glyph"))
}
