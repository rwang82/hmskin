// procedural stand-in photos for demo_wcmp ( the real app's pictures come from
// its backend ): three parking-lot scenes and an avatar, drawn with CoreGraphics.
// swift -O tools/render_demo_photos.swift demo_wcmp/assets/wcmp/image
// ( the pictures are committed; this regenerates them )
import Foundation
import CoreGraphics
import ImageIO
import CoreText
import UniformTypeIdentifiers

func save(_ image: CGImage, _ path: String) {
	let url = URL(fileURLWithPath: path) as CFURL
	let dest = CGImageDestinationCreateWithURL(url, UTType.png.identifier as CFString, 1, nil)!
	CGImageDestinationAddImage(dest, image, nil)
	CGImageDestinationFinalize(dest)
}

func rgb(_ r: CGFloat, _ g: CGFloat, _ b: CGFloat, _ a: CGFloat = 1) -> CGColor {
	CGColor(red: r, green: g, blue: b, alpha: a)
}

func makeContext(_ w: Int, _ h: Int) -> CGContext {
	CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0, space: CGColorSpaceCreateDeviceRGB(),
	           bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
}

func gradient(_ ctx: CGContext, _ rect: CGRect, _ colors: [CGColor], _ start: CGPoint, _ end: CGPoint) {
	let g = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(), colors: colors as CFArray, locations: nil)!
	ctx.drawLinearGradient(g, start: start, end: end, options: [])
}

func rounded(_ ctx: CGContext, _ rect: CGRect, _ radius: CGFloat, _ color: CGColor) {
	ctx.setFillColor(color)
	ctx.addPath(CGPath(roundedRect: rect, cornerWidth: radius, cornerHeight: radius, transform: nil))
	ctx.fillPath()
}

func ellipse(_ ctx: CGContext, _ rect: CGRect, _ color: CGColor) {
	ctx.setFillColor(color)
	ctx.fillEllipse(in: rect)
}

func rect(_ ctx: CGContext, _ r: CGRect, _ color: CGColor) {
	ctx.setFillColor(color)
	ctx.fill(r)
}

// a parking lot at dusk: sky, a block of flats, the asphalt, white bay lines, a car, a P sign
func parkingScene(car: CGColor, carDark: CGColor, sky: [CGColor], sign: Bool) -> CGImage {
	let W = 400, H = 300
	let ctx = makeContext(W, H)
	let full = CGRect(x: 0, y: 0, width: W, height: H)
	gradient(ctx, full, sky, CGPoint(x: 0, y: H), CGPoint(x: 0, y: 90))
	// the building: two slabs with windows and a lit ground floor
	rect(ctx, CGRect(x: 20, y: 110, width: 230, height: 120), rgb(0.56, 0.56, 0.60))
	rect(ctx, CGRect(x: 250, y: 130, width: 130, height: 100), rgb(0.64, 0.63, 0.66))
	for row in 0..<4 { for col in 0..<7 {
		let x = 34 + CGFloat(col) * 31, y = 124 + CGFloat(row) * 26
		rect(ctx, CGRect(x: x, y: y, width: 16, height: 12), (row + col) % 3 == 0 ? rgb(1.0, 0.86, 0.55) : rgb(0.33, 0.36, 0.42))
	} }
	for row in 0..<3 { for col in 0..<4 {
		let x = 262 + CGFloat(col) * 30, y = 142 + CGFloat(row) * 26
		rect(ctx, CGRect(x: x, y: y, width: 16, height: 12), (row + col) % 2 == 0 ? rgb(0.33, 0.36, 0.42) : rgb(1.0, 0.86, 0.55))
	} }
	rect(ctx, CGRect(x: 0, y: 88, width: W, height: 24), rgb(0.30, 0.36, 0.28))   // a hedge
	// the asphalt with a gentle falloff
	gradient(ctx, CGRect(x: 0, y: 0, width: W, height: 90), [rgb(0.36, 0.36, 0.38), rgb(0.25, 0.25, 0.27)], CGPoint(x: 0, y: 90), CGPoint(x: 0, y: 0))
	// bay lines in perspective
	ctx.setLineWidth(4)
	ctx.setStrokeColor(rgb(0.92, 0.92, 0.88))
	for x in [40, 150, 260, 370] {
		ctx.move(to: CGPoint(x: CGFloat(x) + 20, y: 90))
		ctx.addLine(to: CGPoint(x: CGFloat(x) - 10, y: 0))
	}
	ctx.strokePath()
	ctx.setLineWidth(3)
	ctx.move(to: CGPoint(x: 0, y: 86)); ctx.addLine(to: CGPoint(x: W, y: 86)); ctx.strokePath()
	// the car, side view: body, cabin, windows, wheels
	let body = CGRect(x: 90, y: 22, width: 220, height: 44)
	rounded(ctx, body, 16, car)
	let cabin = CGPath(roundedRect: CGRect(x: 130, y: 56, width: 140, height: 44), cornerWidth: 20, cornerHeight: 20, transform: nil)
	ctx.setFillColor(car); ctx.addPath(cabin); ctx.fillPath()
	ctx.setFillColor(rgb(0.55, 0.72, 0.86, 0.9))
	ctx.addPath(CGPath(roundedRect: CGRect(x: 142, y: 62, width: 52, height: 30), cornerWidth: 8, cornerHeight: 8, transform: nil)); ctx.fillPath()
	ctx.addPath(CGPath(roundedRect: CGRect(x: 204, y: 62, width: 52, height: 30), cornerWidth: 8, cornerHeight: 8, transform: nil)); ctx.fillPath()
	rect(ctx, CGRect(x: 196, y: 60, width: 6, height: 36), carDark)   // the pillar
	rect(ctx, CGRect(x: 90, y: 44, width: 220, height: 5), carDark)    // a crease
	rect(ctx, CGRect(x: 300, y: 34, width: 10, height: 10), rgb(1.0, 0.96, 0.70))   // the headlight
	rect(ctx, CGRect(x: 90, y: 34, width: 8, height: 10), rgb(0.90, 0.20, 0.20))    // the tail light
	for x in [125.0, 275.0] {
		ellipse(ctx, CGRect(x: x - 22, y: 10, width: 44, height: 44), rgb(0.12, 0.12, 0.13))
		ellipse(ctx, CGRect(x: x - 15, y: 17, width: 30, height: 30), rgb(0.72, 0.72, 0.74))
		ellipse(ctx, CGRect(x: x - 6, y: 26, width: 12, height: 12), rgb(0.40, 0.40, 0.42))
	}
	// the P sign on a post
	if sign {
		rect(ctx, CGRect(x: 338, y: 40, width: 6, height: 60), rgb(0.55, 0.55, 0.58))
		rounded(ctx, CGRect(x: 318, y: 92, width: 46, height: 46), 8, rgb(0.10, 0.35, 0.75))
		let font = CTFontCreateWithName("Helvetica-Bold" as CFString, 34, nil)
		let attrs = [kCTFontAttributeName: font, kCTForegroundColorAttributeName: rgb(1, 1, 1)] as CFDictionary
		let line = CTLineCreateWithAttributedString(CFAttributedStringCreate(nil, "P" as CFString, attrs)!)
		ctx.textPosition = CGPoint(x: 334, y: 98)
		CTLineDraw(line, ctx)
	}
	return ctx.makeImage()!
}

// a flat portrait: a teal backdrop, a head, shoulders, a collar
func avatar() -> CGImage {
	let W = 240, H = 240
	let ctx = makeContext(W, H)
	gradient(ctx, CGRect(x: 0, y: 0, width: W, height: H), [rgb(0.16, 0.62, 0.50), rgb(0.58, 0.86, 0.70)], CGPoint(x: 0, y: H), CGPoint(x: 0, y: 0))
	ctx.setFillColor(rgb(0.24, 0.44, 0.68))                               // the shirt: two shoulders
	ctx.move(to: CGPoint(x: 40, y: 0)); ctx.addLine(to: CGPoint(x: 40, y: 36))
	ctx.addQuadCurve(to: CGPoint(x: 120, y: 96), control: CGPoint(x: 120, y: 36))
	ctx.addQuadCurve(to: CGPoint(x: 200, y: 36), control: CGPoint(x: 120, y: 36))
	ctx.addLine(to: CGPoint(x: 200, y: 0)); ctx.closePath(); ctx.fillPath()
	ctx.setFillColor(rgb(1, 1, 1))                                        // the collar
	ctx.move(to: CGPoint(x: 100, y: 84)); ctx.addLine(to: CGPoint(x: 120, y: 58)); ctx.addLine(to: CGPoint(x: 140, y: 84))
	ctx.addLine(to: CGPoint(x: 128, y: 94)); ctx.addLine(to: CGPoint(x: 120, y: 82)); ctx.addLine(to: CGPoint(x: 112, y: 94)); ctx.closePath(); ctx.fillPath()
	ellipse(ctx, CGRect(x: 64, y: 150, width: 112, height: 72), rgb(0.22, 0.17, 0.14))   // the hair
	ellipse(ctx, CGRect(x: 76, y: 100, width: 88, height: 96), rgb(0.96, 0.80, 0.66))    // the face over the hair's lower part
	ellipse(ctx, CGRect(x: 98, y: 150, width: 10, height: 8), rgb(0.20, 0.15, 0.12))    // the eyes
	ellipse(ctx, CGRect(x: 132, y: 150, width: 10, height: 8), rgb(0.20, 0.15, 0.12))
	ctx.setStrokeColor(rgb(0.70, 0.45, 0.40)); ctx.setLineWidth(3)                 // the mouth
	ctx.addArc(center: CGPoint(x: 120, y: 130), radius: 14, startAngle: 1.2 * .pi, endAngle: 1.8 * .pi, clockwise: false); ctx.strokePath()
	return ctx.makeImage()!
}

let out = CommandLine.arguments.count > 1 ? CommandLine.arguments[1] : "."
save(parkingScene(car: rgb(0.92, 0.92, 0.94), carDark: rgb(0.70, 0.70, 0.74), sky: [rgb(0.95, 0.72, 0.50), rgb(0.56, 0.62, 0.80)], sign: true), out + "/photo_parking_1.png")
save(parkingScene(car: rgb(0.78, 0.16, 0.18), carDark: rgb(0.55, 0.10, 0.12), sky: [rgb(0.74, 0.84, 0.94), rgb(0.50, 0.68, 0.90)], sign: false), out + "/photo_parking_2.png")
save(parkingScene(car: rgb(0.16, 0.24, 0.42), carDark: rgb(0.10, 0.15, 0.28), sky: [rgb(0.90, 0.90, 0.92), rgb(0.66, 0.72, 0.84)], sign: true), out + "/photo_parking_3.png")
save(avatar(), out + "/avatar.png")
print("rendered")
