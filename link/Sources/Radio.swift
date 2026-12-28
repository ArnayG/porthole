import Foundation
import Combine
import CoreBluetooth
#if os(iOS)
import UIKit
#endif

struct Nearby: Identifiable {
    let device: CBPeripheral
    let name: String
    var id: UUID { device.identifier }
}

// Both CBCentralManager and the peripheral delegate run on the main queue.
// Let the OS handle Secure Connections and passkey entry.
@MainActor
final class Radio: NSObject, ObservableObject, @preconcurrency CBCentralManagerDelegate,
                   @preconcurrency CBPeripheralDelegate {
    static let service = CBUUID(string: "1BCEB403-7213-41F6-9F48-7940B3718E0D")
    static let input = CBUUID(string: "1BCEB404-7213-41F6-9F48-7940B3718E0D")
    static let status = CBUUID(string: "1BCEB405-7213-41F6-9F48-7940B3718E0D")

    enum Mode { case off, finding, pairing, linked }
    @Published private(set) var mode = Mode.off
    @Published private(set) var nearby: [Nearby] = []
    @Published private(set) var tv = ""
    @Published private(set) var clip: Clip?
    @Published private(set) var active = false
    @Published private(set) var playing = false
    @Published private(set) var loading = false
    @Published private(set) var position = 0
    @Published var message = ""

    private let weakLink = "Audio is pausing to refill. Move closer to the TV or try USB speaker."
    private var manager: CBCentralManager?
    private var peripheral: CBPeripheral?
    private var sink: CBCharacteristic?
    private var monitor: CBCharacteristic?
    private var tx = Transfer()
    private var timer: Timer?
    private var lastReport = 0.0, started = 0.0, lastRead = 0.0, lastMove = 0.0
    private var waitingForRead = false, requestedNotifications = false
    private var now: Double { ProcessInfo.processInfo.systemUptime }

    func scan() {
        mode = .finding
        message = ""
        nearby = []
        tv = ""
        started = now
        if timer == nil {
            let t = Timer(timeInterval: 0.08, repeats: true) { [weak self] _ in
                Task { @MainActor in self?.tick() }
            }
            timer = t
            RunLoop.main.add(t, forMode: .common)
        }
        if let manager { centralManagerDidUpdateState(manager) }
        else { manager = CBCentralManager(delegate: self, queue: .main) }
    }
    func centralManagerDidUpdateState(_ central: CBCentralManager) {
        switch central.state {
        case .poweredOn:
            if mode == .finding {
                central.scanForPeripherals(withServices: [Self.service])
            }
        case .unknown, .resetting: break
        case .unauthorized: close("Allow Bluetooth for Porthole Link in Settings.")
        case .poweredOff: close("Turn on Bluetooth, then try again.")
        default: close("Bluetooth is unavailable on this device.")
        }
    }
    func centralManager(_ central: CBCentralManager, didDiscover device: CBPeripheral,
                        advertisementData: [String: Any], rssi RSSI: NSNumber) {
        guard mode == .finding else { return }
        let name = advertisementData[CBAdvertisementDataLocalNameKey] as? String ?? device.name ?? "Porthole"
        let row = Nearby(device: device, name: name)
        if let index = nearby.firstIndex(where: { $0.id == device.identifier }) { nearby[index] = row }
        else { nearby.append(row) }
    }
    func connect(_ row: Nearby) {
        guard mode == .finding, let manager else { return }
        manager.stopScan()
        mode = .pairing
        tv = row.name
        message = ""
        peripheral = row.device
        row.device.delegate = self
        started = now
        manager.connect(row.device)
    }
    func centralManager(_ central: CBCentralManager, didConnect device: CBPeripheral) {
        guard device === peripheral else { central.cancelPeripheralConnection(device); return }
        device.discoverServices([Self.service])
    }
    func centralManager(_ central: CBCentralManager, didFailToConnect device: CBPeripheral,
                        error: Error?) {
        if device === peripheral { close("Couldn’t reach the TV. Check Sound → Bluetooth.") }
    }
    func centralManager(_ central: CBCentralManager, didDisconnectPeripheral device: CBPeripheral,
                        error: Error?) {
        if device === peripheral { close("TV disconnected. Tap Find TV to reconnect.") }
    }
    func peripheral(_ device: CBPeripheral, didDiscoverServices error: Error?) {
        guard device === peripheral else { return }
        guard error == nil, let service = device.services?.first(where: { $0.uuid == Self.service })
        else { close("Couldn’t find the Porthole service."); return }
        device.discoverCharacteristics([Self.input, Self.status], for: service)
    }
    func peripheral(_ device: CBPeripheral, didDiscoverCharacteristicsFor service: CBService,
                    error: Error?) {
        guard device === peripheral else { return }
        guard error == nil, let chars = service.characteristics,
              let input = chars.first(where: { $0.uuid == Self.input }),
              let status = chars.first(where: { $0.uuid == Self.status }),
              input.properties.contains([.write, .writeWithoutResponse]),
              status.properties.contains(.read)
        else { close("Update the TV with the Bluetooth firmware."); return }
        sink = input
        monitor = status
        readReport()
    }
    private func readReport() {
        guard let peripheral, let monitor, !waitingForRead else { return }
        waitingForRead = true
        lastRead = now
        peripheral.readValue(for: monitor)
    }
    func peripheral(_ device: CBPeripheral, didUpdateValueFor ch: CBCharacteristic, error: Error?) {
        guard device === peripheral, ch.uuid == Self.status else { return }
        waitingForRead = false
        guard error == nil, let data = ch.value, Transfer.compatible(data) else {
            close("Pairing didn’t finish. Try again with the fresh code on the TV.")
            return
        }
        let time = now
        lastReport = time
        if mode == .pairing { mode = .linked }
        if !requestedNotifications {
            requestedNotifications = true
            device.setNotifyValue(true, for: ch)
        }
        if tx.active {
            tx.accept(data, now: time)
            sync()
            pump()
        }
    }
    func peripheral(_ device: CBPeripheral, didWriteValueFor ch: CBCharacteristic, error: Error?) {
        if device === peripheral && error != nil { close("The TV couldn’t start playback. Connect again.") }
    }
    func peripheralIsReady(toSendWriteWithoutResponse device: CBPeripheral) {
        if device === peripheral { pump() }
    }
    private func pump() {
        guard mode == .linked, tx.active, let peripheral, let sink else { return }
        let maximum = peripheral.maximumWriteValueLength(for: .withoutResponse)
        guard maximum > 7 else { close("Bluetooth packet size is too small."); return }
        while peripheral.canSendWriteWithoutResponse,
              let data = tx.nextWrite(maximum: maximum, now: now) {
            peripheral.writeValue(data, for: sink, type: .withoutResponse)
        }
    }
    private func tick() {
        let t = now
        if mode == .finding && t-started > 18 && nearby.isEmpty {
            close("No TV found. Leave the TV’s Bluetooth page open and try again.")
        }
        if mode == .pairing && t-started > 65 { close("Pairing timed out. Tap Find TV to retry.") }
        guard mode == .linked else { return }
        // Recover from delayed notifications and from systems which allow
        // reads but do not enable the notification descriptor.
        if t-lastReport > 0.23 && t-lastRead > 0.09 { readReport() }
        if t-lastReport > 8 || (tx.active && t-lastMove > 10) {
            close("The link stopped responding. Move closer and reconnect.")
            return
        }
        pump()
    }

    private func sync() {
        if position != tx.position { position = tx.position; lastMove = now }
        if active != tx.active {
            active = tx.active
            #if os(iOS)
            UIApplication.shared.isIdleTimerDisabled = active
            #endif
        }
        if playing != tx.playing { playing = tx.playing }
        if tx.active && tx.underruns >= 2 && message.isEmpty { message = weakLink }
        if message == weakLink && (!tx.active || tx.underruns == 0) { message = "" }
    }
    private func command(_ bytes: Data) {
        if mode == .linked, let peripheral, let sink {
            peripheral.writeValue(bytes, for: sink, type: .withResponse)
        }
        sync()
    }
    func play(from block: Int) {
        guard mode == .linked, clip != nil, !loading else { return }
        lastMove = now
        command(tx.play(from: block, now: lastMove))
    }
    func toggle() {
        if tx.active { command(tx.stop(at: tx.position)) }
        else { play(from: position) }
    }
    func seek(_ block: Int) {
        if tx.active && block < (clip?.count ?? 0) { play(from: block) }
        else { command(tx.stop(at: block)) }
    }
    func close(_ text: String = "") {
        if manager?.isScanning == true { manager?.stopScan() }
        if let peripheral {
            peripheral.delegate = nil
            if manager?.state == .poweredOn { manager?.cancelPeripheralConnection(peripheral) }
        }
        _ = tx.stop(at: position)
        sync()
        waitingForRead = false
        requestedNotifications = false
        peripheral = nil
        sink = nil
        monitor = nil
        nearby = []
        mode = .off
        message = text
        timer?.invalidate()
        timer = nil
    }
    func choose(_ url: URL) {
        if tx.active { command(tx.stop(at: tx.position)) }
        loading = true
        message = ""
        Task {
            defer { loading = false }
            do {
                let result = try await Task.detached(priority: .userInitiated) { try Clip.read(url) }.value
                tx.load(result)
                clip = result
                sync()
            } catch { message = Clip.Issue.format.localizedDescription }
        }
    }
    func test() {
        guard !loading, mode == .linked else { return }
        let value = Clip.check()
        tx.load(value)
        clip = value
        play(from: 0)
    }
}
