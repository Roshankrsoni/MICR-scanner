#import <React/RCTBridgeModule.h>
#import <ImageIO/ImageIO.h>
#include "../cpp/reader.hpp"
#include "../cpp/fields.hpp"

@interface OpenMicr : NSObject <RCTBridgeModule>
@end
@implementation OpenMicr
RCT_EXPORT_MODULE(OpenMicr)
+ (BOOL)requiresMainQueueSetup { return NO; }
RCT_EXPORT_METHOD(readLine:(NSString *)uri hint:(NSString *)hint resolve:(RCTPromiseResolveBlock)resolve reject:(RCTPromiseRejectBlock)reject) {
  NSURL *url=[NSURL URLWithString:uri];
  if (!url.isFileURL || url.host.length) { reject(@"E_IMAGE",@"Expected a local file",nil); return; }
  CGImageSourceRef source=CGImageSourceCreateWithURL((__bridge CFURLRef)url,nullptr);
  NSDictionary *options=@{(id)kCGImageSourceCreateThumbnailFromImageAlways:@YES,
                          (id)kCGImageSourceCreateThumbnailWithTransform:@YES,
                          (id)kCGImageSourceThumbnailMaxPixelSize:@2400};
  CGImageRef image=source ? CGImageSourceCreateThumbnailAtIndex(source,0,(__bridge CFDictionaryRef)options) : nullptr;
  if (source) CFRelease(source);
  if (!image) { reject(@"E_IMAGE",@"Cannot decode image",nil); return; }
  size_t w=CGImageGetWidth(image), h=CGImageGetHeight(image);
  std::vector<unsigned char> pixels(w*h);
  CGColorSpaceRef space=CGColorSpaceCreateDeviceGray();
  CGContextRef ctx=CGBitmapContextCreate(pixels.data(),w,h,8,w,space,kCGImageAlphaNone);
  CGColorSpaceRelease(space);
  if (!ctx) { CGImageRelease(image); reject(@"E_IMAGE",@"Cannot draw image",nil); return; }
  CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);
  CGContextRelease(ctx);
  CGImageRelease(image);
  auto result=micr::readImage(pixels.data(),w,h,hint.UTF8String ?: "");


  resolve([NSString stringWithUTF8String:result.c_str()]);
}
@end
