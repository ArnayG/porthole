import Foundation

// Radio-independent credit and retry logic, shared by both Apple targets and
// the hardware-free interoperability tests. All times use monotonic seconds.
struct Transfer {
    private(set) var clip: Clip?
    private(set) var token: UInt8 = 0
    private(set) var position = 0
    private(set) var active = false
    private(set) var playing = false
    private(set) var underruns = 0
    private var start = 0, sent = 0, ack = 0, offset = 0, limit = 0
    private var lastAck = 0.0, endTime = 0.0
    private var ready = false

    mutating func load(_ value: Clip) {
        clip = value
        position = 0
        active = false
        playing = false
    }
    mutating func play(from block: Int, now: Double) -> Data {
        let count = clip?.count ?? 0
        guard count > 0 else { return stop(at: 0) }
        token = token == 255 ? 1 : token + 1
        start = block >= count ? 0 : max(0,block)
        position = start
        active = true
        playing = false
        ready = false
        sent = 0
        ack = 0
        offset = 0
        limit = 0
        underruns = 0
        lastAck = now
        endTime = -1
        return Data([1,token])
    }
    mutating func stop(at block: Int) -> Data {
        position = min(clip?.count ?? 0, max(0,block))
        active = false
        playing = false
        return Data([4])
    }
    static func compatible(_ status: Data) -> Bool {
        status.count == 12 && status.first == 1
    }
    mutating func accept(_ status: Data, now: Double) {
        guard active, let clip, Self.compatible(status) else { return }
        let b = [UInt8](status)
        guard b[1] == token, b[2] == 1 || b[2] == 2 else { return }
        let total = clip.count - start
        let next = Int(b[4]) | Int(b[5])<<8 | Int(b[6])<<16 | Int(b[7])<<24
        guard next >= ack, next <= total, Int(b[8]) <= next, Int(b[3])+Int(b[8]) == 128 else { return }
        if next > ack || !ready { lastAck = now }
        ready = true
        ack = next
        position = start + ack - Int(b[8])
        playing = b[9] != 0
        underruns = Int(b[10]) | Int(b[11])<<8
        if b[2] == 2 && ack == total && b[8] == 0 {
            active = false
            playing = false
            position = clip.count
            return
        }
        if sent < ack { sent = ack; offset = 0 }
        // Keep about 0.8 s in the receiver. Cap unacknowledged data on the
        // host, preserve the board's remaining free space and retry whole
        // blocks if a write or an intermediate fragment was dropped.
        if sent > ack && now - lastAck > 0.60 {
            sent = ack
            offset = 0
            lastAck = now
        }
        limit = min(total, ack + 16, ack + min(Int(b[3]), max(0,40-Int(b[8]))))
        if b[2] == 2 { endTime = .infinity }
    }
    mutating func nextWrite(maximum: Int, now: Double) -> Data? {
        guard ready, active, let clip, maximum > 7 else { return nil }
        func number(_ n: Int) -> [UInt8] {
            (0..<4).map { UInt8(truncatingIfNeeded: n >> (8 * $0)) }
        }
        if ack == clip.count-start && now-endTime >= 0.5 {
            endTime = now
            return Data([3, token] + number(ack))
        }
        guard sent < limit else { return nil }
        let size = min(maximum-7, Clip.blockSize-offset)
        let begin = (start+sent)*Clip.blockSize+offset
        var packet = Data([2, token] + number(sent) + [UInt8(offset)])
        packet.append(clip.data[begin..<begin+size])
        offset += size
        if offset == Clip.blockSize { offset = 0; sent += 1 }
        return packet
    }
}
