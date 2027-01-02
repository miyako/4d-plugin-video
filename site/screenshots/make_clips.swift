// Draws the demo clips that the screenshots play: landscapes made only of code, so nothing has to be licensed.
//   swiftc -O make_clips.swift -o make_clips && ./make_clips OUTPUT_FOLDER
// Every clip is H.264 and AAC with tags. "ridge" also has two audio languages, subtitles and chapters.
import AVFoundation
import CoreGraphics
import Foundation

struct Look { let id: String; let en: String; let ja: String; let top: Int; let low: Int; let sun: Int; let far: Int; let near: Int; let night: Bool; let water: Bool; let seed: Double }
let looks = [
  Look(id: "ridge", en: "Ridgeline at Dawn", ja: "夜明けの稜線", top: 0x1F2A5A, low: 0xFFB56B, sun: 0xFFE9B8, far: 0xC9776B, near: 0x141A33, night: false, water: false, seed: 1.0),
  Look(id: "harbour", en: "Quiet Harbour", ja: "静かな入江", top: 0x2E7FA8, low: 0xF6E3C0, sun: 0xFFFFFF, far: 0x7FA9B8, near: 0x17485A, night: false, water: true, seed: 2.3),
  Look(id: "night", en: "Northern Night", ja: "北の夜", top: 0x060A1F, low: 0x1F4F63, sun: 0xE8F1FF, far: 0x1D3E55, near: 0x050914, night: true, water: true, seed: 3.7),
  Look(id: "desert", en: "Red Desert", ja: "赤い砂漠", top: 0xF08A4B, low: 0xFFD9A0, sun: 0xFFF4D6, far: 0xD9693F, near: 0x5A1F1B, night: false, water: false, seed: 4.9),
  Look(id: "snow", en: "First Snow", ja: "初雪", top: 0x8FB4DB, low: 0xF4F1F4, sun: 0xFFFFFF, far: 0xC6D5E6, near: 0x3E5878, night: false, water: false, seed: 6.1),
  Look(id: "dusk", en: "Violet Dusk", ja: "紫の夕暮れ", top: 0x2A1B52, low: 0xF08FA0, sun: 0xFFD3C2, far: 0x8C4F87, near: 0x1B1030, night: false, water: true, seed: 7.4),
]
let space = CGColorSpace(name: CGColorSpace.itur_709)!
func rgb(_ v: Int) -> [CGFloat] { [CGFloat(v >> 16 & 255) / 255, CGFloat(v >> 8 & 255) / 255, CGFloat(v & 255) / 255] }
func color(_ v: [CGFloat], _ a: CGFloat = 1) -> CGColor { CGColor(colorSpace: space, components: v + [a])! }
func mix(_ a: Int, _ b: Int, _ t: CGFloat) -> [CGFloat] { zip(rgb(a), rgb(b)).map { $0 + ($1 - $0) * t } }

func draw(_ c: CGContext, _ w: CGFloat, _ h: CGFloat, _ t: Double, _ k: Look, _ length: Double) {
  let p = CGFloat(t / length), horizon = h * 0.40
  let sky = CGGradient(colorsSpace: space, colors: [color(rgb(k.low)), color(rgb(k.top))] as CFArray, locations: [0, 1])!
  c.drawLinearGradient(sky, start: CGPoint(x: 0, y: horizon * 0.8), end: CGPoint(x: 0, y: h), options: [.drawsBeforeStartLocation])
  if k.night {
    for i in 0..<160 {
      let a = Double(i) * 12.9898 + k.seed, x = abs(sin(a) * 43758.5453).truncatingRemainder(dividingBy: 1), y = abs(sin(a * 1.7) * 23421.631).truncatingRemainder(dividingBy: 1)
      c.setFillColor(color([1, 1, 1], CGFloat(0.35 + 0.4 * sin(t * 2 + a))))
      let r = h * (i % 9 == 0 ? 0.0028 : 0.0016)
      c.fillEllipse(in: CGRect(x: w * x, y: horizon + (h - horizon) * y, width: r * 2, height: r * 2))
    }
  }
  let sx = w * (0.60 + 0.08 * p), sy = horizon + h * (k.night ? 0.36 : 0.10 + 0.20 * p), r = h * (k.night ? 0.05 : 0.075)
  let glow = CGGradient(colorsSpace: space, colors: [color(rgb(k.sun), 0.75), color(rgb(k.sun), 0)] as CFArray, locations: [0, 1])!
  c.drawRadialGradient(glow, startCenter: CGPoint(x: sx, y: sy), startRadius: r * 0.6, endCenter: CGPoint(x: sx, y: sy), endRadius: r * 7, options: [])
  c.setFillColor(color(rgb(k.sun))); c.fillEllipse(in: CGRect(x: sx - r, y: sy - r, width: r * 2, height: r * 2))
  let layers = 6, kept = k.water ? 3 : layers
  for i in 0..<kept {
    let d = CGFloat(i) / CGFloat(layers - 1), base = k.water ? horizon + h * 0.02 : horizon * (1.28 - 1.02 * d)
    let amp = h * (k.water ? 0.10 - 0.02 * Double(i) : 0.10 + 0.03 * Double(d)), f = 2.2 + 0.9 * Double(d), shift = t * (0.010 + 0.045 * Double(d))
    let path = CGMutablePath(); path.move(to: CGPoint(x: 0, y: 0))
    var x: CGFloat = 0
    while x <= w + 4 {
      let u = (Double(x / w) + shift) * f + k.seed * Double(i + 1)
      let n = 0.55 * sin(u * 2.1) + 0.28 * sin(u * 4.7 + 1.3) + 0.11 * sin(u * 11.3 + 0.4) + 0.05 * sin(u * 27.1)
      path.addLine(to: CGPoint(x: x, y: base + CGFloat(amp * n))); x += 4
    }
    path.addLine(to: CGPoint(x: w + 4, y: 0)); path.closeSubpath()
    c.setFillColor(color(mix(k.far, k.near, k.water ? d * 1.6 : d))); c.addPath(path); c.fillPath()
  }
  if k.water {
    let sea = CGGradient(colorsSpace: space, colors: [color(rgb(k.near)), color(mix(k.low, k.near, 0.45))] as CFArray, locations: [0, 1])!
    c.saveGState(); c.clip(to: CGRect(x: 0, y: 0, width: w, height: horizon)); c.drawLinearGradient(sea, start: .zero, end: CGPoint(x: 0, y: horizon), options: [])
    for i in 0..<46 {
      let q = Double(i) / 46, y = horizon * CGFloat(1 - q * q) - 2, spread = CGFloat(0.02 + 0.10 * q) * w
      let len = spread * CGFloat(0.55 + 0.45 * sin(t * 1.7 + Double(i) * 2.1)), off = spread * 0.35 * CGFloat(sin(t * 0.9 + Double(i) * 1.3))
      c.setFillColor(color(rgb(k.sun), CGFloat(0.55 - 0.35 * q))); c.fill(CGRect(x: sx - len + off, y: y, width: len * 2, height: max(1.5, h * CGFloat(0.0015 + 0.004 * q))))
    }
    c.restoreGState()
  }
}

func tag(_ id: AVMetadataIdentifier, _ v: String) -> AVMetadataItem {
  let m = AVMutableMetadataItem(); m.identifier = id; m.value = v as NSString; m.extendedLanguageTag = "und"; return m
}
func image(_ k: Look, _ w: Int, _ h: Int, _ t: Double, _ length: Double) -> CGImage {
  let c = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0, space: space, bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
  draw(c, CGFloat(w), CGFloat(h), t, k, length); return c.makeImage()!
}
func jpeg(_ i: CGImage) -> Data {
  let d = NSMutableData(), o = CGImageDestinationCreateWithData(d, "public.jpeg" as CFString, 1, nil)!
  CGImageDestinationAddImage(o, i, nil); CGImageDestinationFinalize(o); return d as Data
}
// One text sample: a big-endian length, then UTF-8 (what QuickTime text and tx3g share).
func text(_ s: String, _ f: CMFormatDescription, _ at: Double, _ dur: Double) -> CMSampleBuffer {
  var bytes = Data(); let u = Data(s.utf8); bytes.append(UInt8(u.count >> 8)); bytes.append(UInt8(u.count & 255)); bytes.append(u)
  bytes.append(contentsOf: [0, 0, 0, 12, 0x65, 0x6E, 0x63, 0x64, 0, 0, 1, 0])  // 'encd' UTF-8
  var b: CMBlockBuffer?
  CMBlockBufferCreateWithMemoryBlock(allocator: nil, memoryBlock: nil, blockLength: bytes.count, blockAllocator: nil, customBlockSource: nil, offsetToData: 0, dataLength: bytes.count, flags: kCMBlockBufferAssureMemoryNowFlag, blockBufferOut: &b)
  _ = bytes.withUnsafeBytes { CMBlockBufferReplaceDataBytes(with: $0.baseAddress!, blockBuffer: b!, offsetIntoDestination: 0, dataLength: bytes.count) }
  var time = CMSampleTimingInfo(duration: CMTime(seconds: dur, preferredTimescale: 600), presentationTimeStamp: CMTime(seconds: at, preferredTimescale: 600), decodeTimeStamp: .invalid)
  var size = bytes.count, out: CMSampleBuffer?
  CMSampleBufferCreateReady(allocator: nil, dataBuffer: b, formatDescription: f, sampleCount: 1, sampleTimingEntryCount: 1, sampleTimingArray: &time, sampleSizeEntryCount: 1, sampleSizeArray: &size, sampleBufferOut: &out)
  return out!
}
func description(_ subtitle: Bool) -> CMFormatDescription {
  var d = Data()
  func u32(_ v: UInt32) { withUnsafeBytes(of: v.bigEndian) { d.append(contentsOf: $0) } }
  func u16(_ v: UInt16) { withUnsafeBytes(of: v.bigEndian) { d.append(contentsOf: $0) } }
  var f: CMFormatDescription?
  if subtitle {
    u32(64); d.append("tx3g".data(using: .ascii)!); d.append(Data(count: 6)); u16(1)
    u32(0); d.append(1); d.append(0xFF); d.append(Data(count: 4)); u16(0); u16(0); u16(160); u16(1920)
    u16(0); u16(0); u16(1); d.append(0); d.append(56); d.append(Data([255, 255, 255, 255]))
    u32(18); d.append("ftab".data(using: .ascii)!); u16(1); u16(1); d.append(5); d.append("Arial".data(using: .ascii)!)
  } else {
    u32(60); d.append("text".data(using: .ascii)!); d.append(Data(count: 6)); u16(1)
    u32(1); u32(1); d.append(Data(count: 6)); d.append(Data(count: 8)); d.append(Data(count: 8)); u16(0); u16(0); d.append(0); u16(0); d.append(Data(count: 6)); d.append(0)
  }
  let st = d.withUnsafeBytes { CMTextFormatDescriptionCreateFromBigEndianTextDescriptionData(allocator: nil, bigEndianTextDescriptionData: $0.bindMemory(to: UInt8.self).baseAddress!, size: d.count, flavor: nil, mediaType: subtitle ? kCMMediaType_Subtitle : kCMMediaType_Text, formatDescriptionOut: &f) }
  precondition(st == 0, "text description \(st)"); return f!
}

func make(_ k: Look, _ ja: Bool, _ folder: URL) throws {
  let main = k.id == "ridge", w = main ? 1920 : 1280, h = main ? 1080 : 720, fps = 30, length = main ? 24.0 : 6.0 + Double(k.en.count % 4) * 2
  let url = folder.appendingPathComponent("\(k.id)-\(ja ? "ja" : "en").mov"); try? FileManager.default.removeItem(at: url)
  let writer = try AVAssetWriter(outputURL: url, fileType: .mov)
  let art = AVMutableMetadataItem(); art.identifier = .commonIdentifierArtwork; art.dataType = kCMMetadataBaseDataType_JPEG as String; art.value = jpeg(image(k, 480, 480, length * 0.6, length)) as NSData
  writer.metadata = [tag(.commonIdentifierTitle, ja ? k.ja : k.en), tag(.commonIdentifierArtist, ja ? "デモ" : "Demo clip"), tag(.commonIdentifierAlbumName, ja ? "風景" : "Landscapes"), tag(.commonIdentifierCreationDate, "2027"), tag(.commonIdentifierDescription, ja ? "コードで描いた風景" : "Drawn by code"), art]
  let video = AVAssetWriterInput(mediaType: .video, outputSettings: [AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: w, AVVideoHeightKey: h,
    AVVideoColorPropertiesKey: [AVVideoColorPrimariesKey: AVVideoColorPrimaries_ITU_R_709_2, AVVideoTransferFunctionKey: AVVideoTransferFunction_ITU_R_709_2, AVVideoYCbCrMatrixKey: AVVideoYCbCrMatrix_ITU_R_709_2],
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: main ? 9_000_000 : 4_000_000]])
  let pixels = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: video, sourcePixelBufferAttributes: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA, kCVPixelBufferWidthKey as String: w, kCVPixelBufferHeightKey as String: h])
  writer.add(video)
  var audio: [(AVAssetWriterInput, Double)] = []
  for (i, lang) in (main ? ["en", "ja"] : ["en"]).enumerated() {
    let a = AVAssetWriterInput(mediaType: .audio, outputSettings: [AVFormatIDKey: kAudioFormatMPEG4AAC, AVSampleRateKey: 48000, AVNumberOfChannelsKey: 2, AVEncoderBitRateKey: 128000])
    a.extendedLanguageTag = lang; a.marksOutputTrackAsEnabled = i == 0; writer.add(a); audio.append((a, i == 0 ? 220 : 277.2))
  }
  if main { let g = AVAssetWriterInputGroup(inputs: audio.map { $0.0 }, defaultInput: audio[0].0); if writer.canAdd(g) { writer.add(g) } }
  var texts: [(AVAssetWriterInput, [CMSampleBuffer])] = []
  if main {
    let cf = description(false), sf = description(true)
    let chap = AVAssetWriterInput(mediaType: .text, outputSettings: nil, sourceFormatHint: cf); chap.marksOutputTrackAsEnabled = false; chap.extendedLanguageTag = ja ? "ja" : "en"
    writer.add(chap); video.addTrackAssociation(withTrackOf: chap, type: AVAssetTrack.AssociationType.chapterList.rawValue)
    texts.append((chap, (ja ? ["最初の光", "尾根", "谷の霧", "日の出"] : ["First light", "The ridge", "Valley mist", "Sun up"]).enumerated().map { text($1, cf, Double($0) * 6, 6) }))
    let sub = AVAssetWriterInput(mediaType: .subtitle, outputSettings: nil, sourceFormatHint: sf); sub.extendedLanguageTag = ja ? "ja" : "en"
    sub.naturalSize = CGSize(width: 1920, height: 160); sub.transform = CGAffineTransform(translationX: 0, y: 890); writer.add(sub)
    texts.append((sub, (ja ? ["稜線に朝が来る。", "光が谷へ降りていく。", "霧が晴れる。", "一日が始まる。"] : ["Morning reaches the ridge.", "Light moves down the valley.", "The mist lifts.", "The day begins."]).enumerated().map { text($1, sf, Double($0) * 6, 6) }))
  }
  guard writer.startWriting() else { throw writer.error! }
  writer.startSession(atSourceTime: .zero)
  let done = DispatchGroup()
  done.enter(); var n = 0; let total = Int(length) * fps
  video.requestMediaDataWhenReady(on: DispatchQueue(label: "v")) {
    while video.isReadyForMoreMediaData {
      if n == total { video.markAsFinished(); done.leave(); return }
      autoreleasepool {
        var b: CVPixelBuffer?; CVPixelBufferPoolCreatePixelBuffer(nil, pixels.pixelBufferPool!, &b); CVPixelBufferLockBaseAddress(b!, [])
        let c = CGContext(data: CVPixelBufferGetBaseAddress(b!), width: w, height: h, bitsPerComponent: 8, bytesPerRow: CVPixelBufferGetBytesPerRow(b!), space: space, bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
        draw(c, CGFloat(w), CGFloat(h), Double(n) / Double(fps), k, length); CVPixelBufferUnlockBaseAddress(b!, [])
        pixels.append(b!, withPresentationTime: CMTime(value: CMTimeValue(n), timescale: CMTimeScale(fps))); n += 1
      }
    }
  }
  for (input, hz) in audio {
    done.enter(); var at = 0; let all = Int(length) * 48000, chunk = 4800
    var asbd = AudioStreamBasicDescription(mSampleRate: 48000, mFormatID: kAudioFormatLinearPCM, mFormatFlags: kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked, mBytesPerPacket: 4, mFramesPerPacket: 1, mBytesPerFrame: 4, mChannelsPerFrame: 2, mBitsPerChannel: 16, mReserved: 0)
    var fd: CMAudioFormatDescription?; CMAudioFormatDescriptionCreate(allocator: nil, asbd: &asbd, layoutSize: 0, layout: nil, magicCookieSize: 0, magicCookie: nil, extensions: nil, formatDescriptionOut: &fd)
    input.requestMediaDataWhenReady(on: DispatchQueue(label: "a\(hz)")) {
      while input.isReadyForMoreMediaData {
        if at >= all { input.markAsFinished(); done.leave(); return }
        var s = [Int16](repeating: 0, count: chunk * 2)
        for i in 0..<chunk { let t = Double(at + i) / 48000, v = (sin(t * hz * 6.28318) + 0.6 * sin(t * hz * 1.5 * 6.28318)) * 900 * (0.6 + 0.4 * sin(t)); s[i * 2] = Int16(v); s[i * 2 + 1] = Int16(v) }
        var b: CMBlockBuffer?; let size = chunk * 4
        CMBlockBufferCreateWithMemoryBlock(allocator: nil, memoryBlock: nil, blockLength: size, blockAllocator: nil, customBlockSource: nil, offsetToData: 0, dataLength: size, flags: kCMBlockBufferAssureMemoryNowFlag, blockBufferOut: &b)
        CMBlockBufferReplaceDataBytes(with: s, blockBuffer: b!, offsetIntoDestination: 0, dataLength: size)
        var sb: CMSampleBuffer?; CMAudioSampleBufferCreateReadyWithPacketDescriptions(allocator: nil, dataBuffer: b!, formatDescription: fd!, sampleCount: chunk, presentationTimeStamp: CMTime(value: CMTimeValue(at), timescale: 48000), packetDescriptions: nil, sampleBufferOut: &sb)
        input.append(sb!); at += chunk
      }
    }
  }
  for (input, samples) in texts {
    done.enter(); var i = 0
    input.requestMediaDataWhenReady(on: DispatchQueue(label: "t")) { while input.isReadyForMoreMediaData { if i == samples.count { input.markAsFinished(); done.leave(); return }; input.append(samples[i]); i += 1 } }
  }
  done.wait(); let end = DispatchSemaphore(value: 0); writer.finishWriting { end.signal() }; end.wait()
  if writer.status != .completed { throw writer.error! }
  print(url.lastPathComponent)
}

let out = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
try FileManager.default.createDirectory(at: out, withIntermediateDirectories: true)
let jobs = looks.flatMap { [($0, false), ($0, true)] }
DispatchQueue.concurrentPerform(iterations: jobs.count) { i in
  do { try make(jobs[i].0, jobs[i].1, out) } catch { print("FAILED \(jobs[i].0.id): \(error)"); exit(1) }
}
