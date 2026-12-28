import Foundation

@main struct PhoneTest {
    static func main() throws {
        let args = CommandLine.arguments
        guard args.count == 4, let mtu = Int(args[3]) else { throw Clip.Issue.format }
        let clip = try Clip.read(URL(fileURLWithPath: args[1]))
        // Some MP3 encoders include a few padding frames.
        let tolerance = args[1].hasSuffix(".mp3") ? 4 : 1
        precondition(abs(clip.count - 400) <= tolerance && clip.data.count%163 == 0)
        precondition(Clip.check().count == 100)
        if mtu == 182 && args[1].hasSuffix(".wav") {
            exerciseTransport(clip, mtu: 182, credits: 3, loss: false)
            exerciseTransport(clip, mtu: 182, credits: 4, loss: true)
            exerciseTransport(clip, mtu: 64, credits: 9, loss: true)
            exerciseTransport(clip, mtu: 20, credits: 5, loss: true)
        }
        var tx = Transfer()
        tx.load(clip)
        var wire = Data()
        func write(_ data: Data) {
            precondition(data.count <= mtu)
            wire.append(UInt8(data.count))
            wire.append(data)
        }
        func report(_ n: Int, _ queued: Int, _ state: UInt8 = 1) -> Data {
            var bytes: [UInt8] = [1,tx.token,state,UInt8(128-queued)]
            for i in 0..<4 { bytes.append(UInt8(truncatingIfNeeded: n>>(8*i))) }
            return Data(bytes+[UInt8(queued),1,0,0])
        }
        write(tx.play(from: 0, now: 1))
        precondition(tx.nextWrite(maximum: mtu, now: 1) == nil)
        var t = 1.1, n = 0
        tx.accept(report(0,0),now: t)
        while n < clip.count {
            let before = n
            while let p = tx.nextWrite(maximum: mtu, now: t) {
                precondition(p[0] == 2)
                write(p)
                if p.count+Int(p[6]) == 170 { n += 1 }
            }
            precondition(n > before && n <= before + 16)
            t += 0.08
            tx.accept(report(n, min(11,n)),now: t)
        }
        guard let end = tx.nextWrite(maximum: mtu,now: t) else { throw Clip.Issue.empty }
        precondition(end[0] == 3)
        write(end)
        tx.accept(report(n,0,2),now: t+0.3)
        precondition(!tx.active && tx.position == clip.count)
        try wire.write(to: URL(fileURLWithPath: args[2]))

        // Delayed notifications, stale tokens, underruns, seek and lost writes.
        let old = report(n,0,2)
        _ = tx.play(from: 54,now: 2)
        tx.accept(old,now: 2.1)
        precondition(tx.nextWrite(maximum: 182,now: 2.2) == nil)
        tx.accept(report(0,0),now: 2.2)
        let first = tx.nextWrite(maximum: 182,now: 2.2)!
        precondition(first.suffix(163)==clip.data[54*163..<55*163])
        tx.accept(report(0,0),now: 2.9)
        precondition(tx.nextWrite(maximum: 182,now: 2.9) == first)
        tx.accept(report(1,0),now: 3.0)
        precondition(tx.position == 55)
        precondition(tx.stop(at: tx.position) == Data([4]))
        precondition(tx.nextWrite(maximum: 182,now: 4.0) == nil)
        print("Apple sender · \(clip.count) blocks at \(mtu) B/write, retries, pause, seek and drain passed")
    }
}
