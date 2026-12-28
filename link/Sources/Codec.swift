import AVFoundation
import Foundation

struct Clip {
    static let rate = 16000
    static let samples = 320
    static let blockSize = 163
    let title: String
    let data: Data
    var count: Int { data.count / Clip.blockSize }

    enum Issue: LocalizedError {
        case empty, format
        var errorDescription: String? {
            self == .empty ? "There are no audio samples in this file." :
              "Choose a local, unprotected audio file such as a WAV, MP3 or M4A."
        }
    }

    static func read(_ url: URL) throws -> Clip {
        let scoped = url.startAccessingSecurityScopedResource()
        defer { if scoped { url.stopAccessingSecurityScopedResource() } }
        let file = try AVAudioFile(forReading: url)
        let source = file.processingFormat
        guard let target = AVAudioFormat(standardFormatWithSampleRate: Double(rate), channels: 1),
              let converter = AVAudioConverter(from: source, to: target),
              let input = AVAudioPCMBuffer(pcmFormat: source, frameCapacity: 8192),
              let output = AVAudioPCMBuffer(pcmFormat: target, frameCapacity: 3200)
        else { throw Issue.format }
        converter.downmix = true
        var eof = false, encoder = Encoder()
        var fileError: Error?
        // Keep only compressed blocks and a small rolling conversion window.
        // No copy of the source file is written to disk or to the TV.
        while true {
            var error: NSError?
            output.frameLength = 0
            let status = converter.convert(to: output, error: &error) { count, result in
                // AVAudioFile can throw a nil NSError on a read exactly
                // at EOF. Tell the converter to drain before issuing it.
                let remaining = file.length - file.framePosition
                if eof || remaining <= 0 {
                    eof = true
                    result.pointee = .endOfStream
                    return nil
                }
                do {
                    let n = min(Int64(min(count, input.frameCapacity)), remaining)
                    try file.read(into: input, frameCount: AVAudioFrameCount(n))
                } catch { fileError = error }
                guard fileError == nil, input.frameLength > 0 else {
                    eof = true
                    result.pointee = .endOfStream
                    return nil
                }
                result.pointee = .haveData
                return input
            }
            if let error = fileError { throw error }
            if let error { throw error }
            guard status != .error, let mono = output.floatChannelData?[0] else { throw Issue.format }
            for i in 0..<Int(output.frameLength) { encoder.push(mono[i]) }
            if status == .endOfStream { break }
            if output.frameLength == 0 && (eof || status == .inputRanDry) { break }
        }
        let data = encoder.finish()
        guard !data.isEmpty else { throw Issue.empty }
        return Clip(title: url.deletingPathExtension().lastPathComponent, data: data)
    }

    // A short low-level sweep for setup, with no file picker or media access.
    static func check() -> Clip {
        var encoder = Encoder()
        for i in 0..<(rate*2) {
            let t = Double(i)/Double(rate)
            let fade = min(1.0, t*12, (2-t)*12)
            encoder.push(Float(0.22 * fade * sin(2 * Double.pi * (245*t + 205*t*t))))
        }
        return Clip(title: "Speaker check", data: encoder.finish())
    }
}

// Independent IMA ADPCM blocks. Each has a little-endian starting sample,
// an index and 319 low-first nibbles. Seeking needs no previous decoder state.
private struct Encoder {
    private static let steps = [
        7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,
        73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,
        408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,
        1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,
        5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,
        18500,20350,22385,24623,27086,29794,32767
    ]
    private static let adjust = [-1,-1,-1,-1,2,4,6,8]
    private var data = Data()
    private var position = 0, index = 0, prediction = 0, pending = 0

    mutating func push(_ sample: Float) {
        let target = sample.isFinite ? Int(max(-32768, min(32767, sample*32768))) : 0
        if position == 0 {
            prediction = target
            data.append(UInt8(truncatingIfNeeded: target))
            data.append(UInt8(truncatingIfNeeded: target >> 8))
            data.append(UInt8(index))
        } else {
            var delta = abs(target-prediction)
            let step = Self.steps[index]
            var code = target < prediction ? 8 : 0
            var diff = step >> 3
            for shift in 0...2 {
                let size = step >> shift
                if delta >= size {
                    code |= 4 >> shift
                    delta -= size
                    diff += size
                }
            }
            prediction = min(32767, max(-32768, prediction + (code & 8 == 0 ? diff : -diff)))
            index = min(88, max(0, index + Self.adjust[code & 7]))
            if position & 1 == 1 { pending = code }
            else { data.append(UInt8(pending | (code << 4))) }
            if position == Clip.samples-1 { data.append(UInt8(pending)) }
        }
        position = (position+1) % Clip.samples
    }
    mutating func finish() -> Data {
        while position != 0 { push(0) }
        return data
    }
}
