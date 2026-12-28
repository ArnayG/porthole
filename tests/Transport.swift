import Foundation

// Deterministic model of 5 ms I2S ticks, bursty connection events, variable
// ATT payload limits and notifications paced by a busy LCD. No RF claims.
func exerciseTransport(_ clip: Clip, mtu: Int, credits: Int, loss: Bool) {
    reset_receiver()
    var tx = Transfer()
    tx.load(clip)
    func deliver(_ data: Data) -> Bool {
        data.withUnsafeBytes { receive_write($0.bindMemory(to: UInt8.self).baseAddress, Int32(data.count)) != 0 }
    }
    precondition(deliver(tx.play(from: 0, now: 0)))
    var produced = 0, removed = false, retried = false, lostEnd = false
    var report = [UInt8](repeating: 0, count: 12)
    var reportAt = 10, events = 0, feedback = 0
    for ms in stride(from: 0, through: 90000, by: 5) {
        let now = Double(ms)/1000
        produced += Int(play_tick())
        if ms >= reportAt {
            read_status(&report)
            if !loss || feedback % 11 != 4 { tx.accept(Data(report), now: now) }
            feedback += 1
            reportAt += [65,95,80,75][feedback % 4]
        }
        if !tx.active { break }
        if ms % 30 == 0 {
            events += 1
            for _ in 0..<credits {
                guard let data = tx.nextWrite(maximum: mtu, now: now) else { break }
                if loss && data[0] == 2 && data[2] == 121 && data[3] == 0 {
                    if removed && data[6] == 0 { retried = true }
                    if !removed && (data[6] > 0 || mtu >= 170) { removed = true; continue }
                }
                if loss && data[0] == 3 && !lostEnd { lostEnd = true; continue }
                let accepted = deliver(data)
                if !loss { precondition(accepted) }
            }
        }
    }
    precondition(!tx.active && tx.position == clip.count)
    precondition(produced == clip.count * 960)
    if loss { precondition(removed && retried && lostEnd) }
    if mtu >= 64 { precondition(tx.underruns == 0) }
    if mtu == 20 { precondition(tx.underruns >= 2) }
    print("Duplex · \(mtu) B/write, \(events) events, loss \(loss), \(produced) samples, \(tx.underruns) refills")
}
