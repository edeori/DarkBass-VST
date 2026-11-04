# DarkBass product image

Created with the built-in imagegen tool, using the actual plugin UI screenshot
`build/ui-0.1.2.png` as the reference. The panel and controls are unchanged in 0.1.3.
Final project asset: `darkbass-product.png`. Matching webshop asset:
`mothproduction-web/site/www/user/pages/06.shop/darkbass-product.png`.

Final prompt:

> Use case: product-mockup. Create a polished webshop product image for the Moth Production DarkBass bass distortion software plugin, using the attached actual UI as the product reference. Preserve the complete front panel accurately: black marble, silver moth artwork, eight knobs, four small switches including ATTACK and GRUNT, two footswitches, all existing labels and DARKBASS / MOTH PRODUCTION branding. Front-on camera, no perspective distortion, centered complete panel occupying about 88% of the width on a subtle dark charcoal studio background, gentle rim lighting and soft grounded shadow. Landscape 4:3 composition. Improve the catalog presentation, do not redesign controls or invent features. No packaging box, no extra logos, no additional words, no price badge, no watermark. It must read as the exact software product pictured, not a different pedal.

Inspected for control count, Attack/Grunt labels, branding and readable text.

## Transparent cutout — 2026-11-04

Current webshop asset: `darkbass-product-transparent.png` (RGBA PNG).
The existing product image was edited with imagegen; the complete pedal, rim,
connectors, labels and controls are retained. The website now references this
new filename, avoiding stale cached backgrounds.

Edit prompt:

> Precisely remove the entire background from this existing DarkBass product photograph. Preserve the exact pedal face, every control, all text and artwork, the complete silver rim and the three protruding top connectors. Make a clean professionally masked cutout following the real outer silhouette, including the small gaps around the top connectors. Outside the product must be fully transparent alpha, with no background, no ground shadow, no haze or dark halo, no checkerboard drawn into pixels. Do not redesign, repaint or change any part of the product. Keep the entire product uncropped, centered with small transparent margins.

Validated alpha presence and inspected the cutout and its use in the newsletter.
The live shop references the new asset; existing product settings are unchanged.
