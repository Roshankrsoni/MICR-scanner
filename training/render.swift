import AppKit
import Foundation
func render(_ path:String,_ dst:String,_ scale:CGFloat){
 let img=NSImage(contentsOfFile:path)!
 let w=Int(round(img.size.width*scale)),h=Int(round(img.size.height*scale))
 let rep=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:w,pixelsHigh:h,bitsPerSample:8,samplesPerPixel:1,hasAlpha:false,isPlanar:false,colorSpaceName:.deviceWhite,bytesPerRow:w,bitsPerPixel:8)!
 NSGraphicsContext.saveGraphicsState()
 NSGraphicsContext.current=NSGraphicsContext(bitmapImageRep:rep)!
 let box=NSRect(x:0,y:0,width:w,height:h)
 NSColor.white.setFill();box.fill()
 img.draw(in:box)
 NSGraphicsContext.restoreGraphicsState()
 var data=Data("\(w) \(h)\n".utf8)
 data.append(rep.bitmapData!,count:w*h)
 try! data.write(to:URL(fileURLWithPath:dst))
}
for c in "0123456789TADU" {render("training/font/\(c).svg","build/bench/\(c).glyph",10)}
for name in try! FileManager.default.contentsOfDirectory(atPath:"training/benchmark") where name.hasSuffix(".tif"){
 let path="training/benchmark/"+name
 let img=NSImage(contentsOfFile:path)!
 render(path,"build/bench/"+name+".gray",CGFloat(img.representations[0].pixelsWide)/img.size.width)
}
for name in try! FileManager.default.contentsOfDirectory(atPath:"training/unseen") where name.hasSuffix(".tif"){
 let path="training/unseen/"+name
 let img=NSImage(contentsOfFile:path)!
 render(path,"build/unseen/"+name+".gray",CGFloat(img.representations[0].pixelsWide)/img.size.width)
}
