#pragma once
// Original JUCE plate coordinates, expressed in unflipped AppKit space.
namespace pedal {
struct Art {
  NSImage *plate = nil, *foot = nil;
  NSFont *heading = nil, *labelFont = nil;
  static NSFont *font(NSString *key) {
    auto url = resourceURL(key, @"ttf");
    auto data = [NSData dataWithContentsOfURL:url];
    if (!data)
      return [NSFont systemFontOfSize:20];
    auto provider = CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
    auto face = CGFontCreateWithDataProvider(provider);
    CGDataProviderRelease(provider);
    if (!face)
      return [NSFont systemFontOfSize:20];
    NSFont *result = CFBridgingRelease(
        CTFontCreateWithGraphicsFont(face, 20, nullptr, nullptr));
    CGFontRelease(face);
    return result;
  }
  void load() {
    plate = asset(@"Footswitch-Free Marble Moth Pedal Design");
    foot = asset(@"footswitch");
    for (NSImage *img in @[ plate ?: [NSImage new], foot ?: [NSImage new] ]) {
      auto rep = img.representations.firstObject;
      if (rep)
        img.size = NSMakeSize(rep.pixelsWide, rep.pixelsHigh);
    }
    heading = font(@"oxanium_bold");
    labelFont = font(@"barlow_condensed_medium");
  }
  void paint(const Snapshot &s) {
    [NSGraphicsContext saveGraphicsState];
    auto t = [NSAffineTransform transform];
    [t scaleBy:.75];
    [t concat];
    NSGraphicsContext.currentContext.imageInterpolation =
        NSImageInterpolationHigh;
    auto image = [](NSImage *im, NSRect dst, NSRect src) {
      [im drawInRect:dst
            fromRect:src
           operation:NSCompositingOperationSourceOver
            fraction:1];
    };
    image(plate, NSMakeRect(0, 0, 1248, 1024),
          NSMakeRect(0, plate.size.height - 1024, 1248, 1024));
    for (double x : {334., 848.})
      image(plate, NSMakeRect(x, 596, 63, 126),
            NSMakeRect(592, plate.size.height - 306, 24, 126));
    auto text = [&](NSString *str, double x, double y, double size,
                    bool bold = false) {
      NSFont *base = bold ? heading : labelFont;
      auto f = [NSFontManager.sharedFontManager
          convertFont:base
               toSize:size * base.pointSize / (base.ascender - base.descender)];
      auto attrs = @{
        NSFontAttributeName : f,
        NSForegroundColorAttributeName : [NSColor colorWithRed:.871
                                                         green:.863
                                                          blue:.835
                                                         alpha:1]
      };
      auto b = [str sizeWithAttributes:attrs];
      [str drawAtPoint:NSMakePoint(x - b.width * .5, 1024 - y - b.height * .5)
          withAttributes:attrs];
    };
    auto circle = [](double x, double y, double d, NSColor *color) {
      [color setFill];
      [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - d / 2, y - d / 2,
                                                         d, d)] fill];
    };
    for (int i = 0; i < 8; i++) {
      double x = targets[i].x / .75, y = targets[i].y / .75;
      text([@(controls[i].name) uppercaseString], x, y - 115.5, 23, true);
      NSString *v =
          i == 0   ? [NSString stringWithFormat:@"%.1f", 48 * s[i]]
          : i <= 2 ? [NSString stringWithFormat:@"%ld %%", lround(s[i] * 100)]
                   : [NSString stringWithFormat:@"%.1f dB",
                                                std::abs(s[i] - .5) < .001
                                                    ? 0.
                                                    : (s[i] - .5) *
                                                          (i == 3 ? 48 : 24)];
      text(v, x, y + 81.5, 21);
      [NSGraphicsContext saveGraphicsState];
      auto a = [NSAffineTransform transform];
      [a translateXBy:x yBy:1024 - y];
      [a rotateByDegrees:135 - 270 * s[i]];
      [a scaleBy:144. / 256];
      [a concat];
      auto path = [NSBezierPath bezierPath];
      for (int k = 0; k < 160; k++) {
        double ang = 2 * M_PI * k / 160, r = 108 + 3 * std::cos(10 * ang);
        NSPoint p = NSMakePoint(r * std::sin(ang), r * std::cos(ang));
        if (k)
          [path lineToPoint:p];
        else
          [path moveToPoint:p];
      }
      [path closePath];
      [NSGraphicsContext saveGraphicsState];
      NSShadow *shadow = [NSShadow new];
      shadow.shadowBlurRadius = 12;
      shadow.shadowOffset = NSMakeSize(0, -8);
      [shadow set];
      [NSColor.blackColor setFill];
      [path fill];
      [NSGraphicsContext restoreGraphicsState];
      [path addClip];
      image(plate, NSMakeRect(-128, -128, 256, 256),
            NSMakeRect(1242, plate.size.height - 662, 256, 256));
      [NSGraphicsContext restoreGraphicsState];
    }
    for (int i = 8; i < 12; i++) {
      double x = targets[i].x / .75, y = 1024 - targets[i].y / .75;
      int k = int(lround(2 * s[i]));
      if (i >= 10)
        text([@(controls[i].name) uppercaseString], x, 621.5, 23, true);
      for (int j = 0; j < 3; j++) {
        const auto r = choice(i, j);
        const bool active = j == k;
        auto box = NSMakeRect((r.x - r.w / 2) / .75 + 1,
                              1024 - (r.y + r.h / 2) / .75 + 2,
                              r.w / .75 - 2, r.h / .75 - 4);
        auto tile = [NSBezierPath bezierPathWithRoundedRect:box
                                                   xRadius:5 yRadius:5];
        NSColor *amber = [NSColor colorWithRed:1 green:.78 blue:.28 alpha:1];
        [(active ? amber : [NSColor colorWithWhite:.075 alpha:.97]) setFill];
        [tile fill];
        [[NSColor colorWithWhite:.85 alpha:.38] setStroke];
        [tile stroke];
        NSString *name = @(controls[i].choices[j]);
        if (i >= 10)
          name = name.uppercaseString;
        NSFont *font = [NSFontManager.sharedFontManager
            convertFont:labelFont toSize:i < 10 ? 17 : 20];
        auto attrs = @{
          NSFontAttributeName : font,
          NSForegroundColorAttributeName : active ? NSColor.blackColor
                                                   : NSColor.whiteColor
        };
        auto size = [name sizeWithAttributes:attrs];
        [name drawAtPoint:NSMakePoint(NSMidX(box) - size.width / 2,
                                      NSMidY(box) - size.height / 2)
           withAttributes:attrs];
      }
      circle(x, y, 29 / .75, [NSColor colorWithWhite:.76 alpha:1]);
      circle(x, y, 25 / .75, [NSColor colorWithWhite:.065 alpha:1]);
      NSPoint tip = NSMakePoint(x + sin((k - 1) * .6) * 22 / .75,
                                y + cos((k - 1) * .6) * 22 / .75);
      auto path = [NSBezierPath bezierPath];
      [path moveToPoint:NSMakePoint(x, y)];
      [path lineToPoint:tip];
      path.lineWidth = 12;
      [NSColor.blackColor setStroke];
      [path stroke];
      path.lineWidth = 8;
      [[NSColor colorWithWhite:.72 alpha:1] setStroke];
      [path stroke];
      circle(tip.x, tip.y, 8, [NSColor colorWithWhite:.93 alpha:1]);
    }
    for (int i : {12, 13}) {
      double x = i == 12 ? 227 : 1018;
      bool lit = i == 12 ? s[i] > .5 : s[i] < .5;
      if (lit)
        circle(x, 347, 40,
               [NSColor colorWithRed:.85 green:.16 blue:.19 alpha:.33]);
      circle(x, 347, 16,
             lit ? [NSColor colorWithRed:.925 green:.16 blue:.2 alpha:1]
                 : [NSColor colorWithRed:.235 green:.094 blue:.098 alpha:1]);
      [NSGraphicsContext saveGraphicsState];
      auto a = [NSAffineTransform transform];
      [a translateXBy:x yBy:234];
      [a scaleBy:72 / .56 / 277];
      [a translateXBy:-126.75 yBy:128.75 - 277];
      [a concat];
      auto clip = [NSBezierPath bezierPath];
      [clip moveToPoint:NSMakePoint(127, 270)];
      for (auto p :
           {NSMakePoint(211, 229), NSMakePoint(249, 113), NSMakePoint(206, 61),
            NSMakePoint(127, 25), NSMakePoint(48, 62), NSMakePoint(8, 136),
            NSMakePoint(40, 228)})
        [clip lineToPoint:p];
      [clip closePath];
      [clip addClip];
      draw(foot, NSMakeRect(0, 0, 257, 277));
      [NSGraphicsContext restoreGraphicsState];
      text(i == 12 ? @"DISTORTION" : @"ENGAGE", x, 860, 22, true);
    }
    text(@"D A R K B A S S", 622, 869, 33, true);
    text(@"M O T H   P R O D U C T I O N", 622, 903, 17);
    [NSGraphicsContext restoreGraphicsState];
  }
};
} // namespace pedal
