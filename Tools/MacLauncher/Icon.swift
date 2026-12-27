import AppKit

func ink(_ hex: Int) -> NSColor {
    NSColor(srgbRed: CGFloat(hex >> 16) / 255, green: CGFloat((hex >> 8) & 255) / 255,
            blue: CGFloat(hex & 255) / 255, alpha: 1)
}
func shape(_ points: [(CGFloat, CGFloat)], _ colour: Int) {
    let path = NSBezierPath()
    for (i, p) in points.enumerated() {
        let pt = NSPoint(x: p.0, y: p.1)
        if i == 0 { path.move(to: pt) } else { path.line(to: pt) }
    }
    path.close()
    ink(colour).setFill()
    path.fill()
}
func pine(_ x: CGFloat, _ y: CGFloat, _ height: CGFloat, _ colour: Int) {
    for i in 0..<4 {
        let radius = height * (0.118 + CGFloat(i) * 0.029)
        let top = y + height * (1 - CGFloat(i) * 0.19)
        shape([(x,top),(x+radius,top-height*0.42),(x,top-height*0.35),
               (x-radius,top-height*0.42)], colour)
    }
}
func tile() {
    let rect = NSRect(x: 94, y: 94, width: 836, height: 836)
    let edge = NSBezierPath(roundedRect: rect, xRadius: 190, yRadius: 190)
    edge.addClip()
    NSGradient(starting: ink(0x103530), ending: ink(0x276365))!.draw(in: rect, angle: 78)
    let gold = 0xffdc85
    ink(gold).setFill()
    NSBezierPath(ovalIn: NSRect(x: 445, y: 700, width: 134, height: 134)).fill()
    shape([(70,484),(186,644),(265,594),(398,734),(505,644),(606,720),
           (715,596),(790,669),(962,530),(962,172),(70,172)],0x578882)
    shape([(70,600),(252,560),(357,606),(533,480),(740,628),(960,560),
           (960,110),(70,110)],0x23605a)
    shape([(80,509),(327,408),(500,329),(780,467),(953,530),(953,80),(80,80)],0x0c3633)
    for (i, x) in [128,188,224,282,334,711,763,813,858,914].enumerated() {
        pine(CGFloat(x), 353, CGFloat([323,421,252,202,140,190,250,416,289,374][i]),0x0c3633)
    }
    // An illuminated Y with a leaf on each stem.
    shape([(273,650),(439,650),(439,620),(407,612),(516,465),(623,612),
           (589,620),(589,650),(755,650),(755,620),(697,606),(551,411),
           (551,279),(623,262),(623,229),(401,229),(401,262),(473,279),
           (473,411),(325,606),(273,620)],gold)
    for side in [-1.0,1.0] as [CGFloat] {
        let leaf = NSBezierPath()
        leaf.move(to: NSPoint(x:512+side*94,y:351))
        leaf.curve(to:NSPoint(x:512+side*225,y:449),
                   controlPoint1:NSPoint(x:512+side*99,y:432),
                   controlPoint2:NSPoint(x:512+side*182,y:429))
        leaf.curve(to:NSPoint(x:512+side*94,y:351),
                   controlPoint1:NSPoint(x:512+side*196,y:389),
                   controlPoint2:NSPoint(x:512+side*160,y:349))
        ink(0xb9ca71).setFill()
        leaf.fill()
    }
    ink(0x759078).setStroke()
    edge.lineWidth = 14
    edge.stroke()
}
for pointSize in [16,32,128,256,512] {
    for factor in 1...2 {
        let n = pointSize * factor
        let bitmap = NSBitmapImageRep(bitmapDataPlanes:nil, pixelsWide:n, pixelsHigh:n,
              bitsPerSample:8, samplesPerPixel:4, hasAlpha:true, isPlanar:false,
              colorSpaceName:.deviceRGB, bytesPerRow:0, bitsPerPixel:0)!
        NSGraphicsContext.saveGraphicsState()
        NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep:bitmap)!
        let scale = CGFloat(n)/1024
        NSGraphicsContext.current!.cgContext.scaleBy(x:scale,y:scale)
        tile()
        NSGraphicsContext.restoreGraphicsState()
        let suffix = factor == 2 ? "@2x" : ""
        let name = "icon_\(pointSize)x\(pointSize)\(suffix).png"
        let url = URL(fileURLWithPath:CommandLine.arguments[1]).appendingPathComponent(name)
        try bitmap.representation(using:.png,properties:[:])!.write(to:url)
    }
}
