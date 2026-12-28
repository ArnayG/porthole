import SwiftUI
import UniformTypeIdentifiers
#if os(macOS)
import AppKit

final class AppDelegate: NSObject, NSApplicationDelegate {
    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }
}
#endif

@main
struct PortholeApp: App {
    #if os(macOS)
    @NSApplicationDelegateAdaptor(AppDelegate.self) private var appDelegate
    #endif
    var body: some Scene {
        #if os(macOS)
        Window("Porthole Link", id: "player") {
            Player().frame(width: 410, height: 660)
        }
        .windowResizability(.contentSize)
        .windowStyle(.hiddenTitleBar)
        #else
        WindowGroup { Player() }
        #endif
    }
}

private let pine = Color(red: 0.075, green: 0.26, blue: 0.213)
private let deep = Color(red: 0.046, green: 0.156, blue: 0.137)
private let paper = Color(red: 1.0, green: 0.949, blue: 0.815)
private let amber = Color(red: 1.0, green: 0.754, blue: 0.278)
private let mint = Color(red: 0.587, green: 0.895, blue: 0.747)
private let poppy = Color(red: 0.86, green: 0.235, blue: 0.12)

private struct KeyStyle: ButtonStyle {
    var fill: Color = paper
    var ink: Color = deep
    var corner: CGFloat = 12
    @Environment(\.isEnabled) private var enabled
    func makeBody(configuration: Configuration) -> some View {
        configuration.label.font(.system(size: 16, weight: .bold, design: .rounded))
            .lineLimit(1).minimumScaleFactor(0.78)
            .foregroundStyle(ink).padding(.horizontal, 14).frame(minHeight: 44)
            .background(fill, in: RoundedRectangle(cornerRadius: corner))
            .overlay(RoundedRectangle(cornerRadius: corner).strokeBorder(deep, lineWidth: 1.7))
            .compositingGroup()
            .shadow(color: .black.opacity(0.35), radius: 0, y: configuration.isPressed ? 0 : 3)
            .offset(y: configuration.isPressed ? 3 : 0)
            .opacity(enabled ? 1 : 0.55)
    }
}

struct Player: View {
    @StateObject private var radio = Radio()
    @State private var pick = false
    @State private var drag: Double?
    private var block: Int { Int(drag ?? Double(radio.position)) }
    private var total: Int { radio.clip?.count ?? 0 }
    private var linked: Bool { radio.mode == .linked }
    private func time(_ n: Int) -> String { String(format: "%02d:%02d", n/3000, n/50%60) }
    private var heading: String {
        switch radio.mode {
        case .off: return "Connect your TV"
        case .finding: return radio.nearby.isEmpty ? "Looking nearby" : "Choose your TV"
        case .pairing: return "Pair with " + radio.tv
        case .linked: return radio.tv
        }
    }
    private var help: String {
        switch radio.mode {
        case .off, .finding: return "On the TV, tap Sound → Bluetooth."
        case .pairing: return "Enter the six digits shown on the TV when prompted."
        case .linked: return "Keep this app open while you listen."
        }
    }
    private var nameplate: some View {
        HStack(alignment: .center, spacing: 10) {
            Text("Porthole").font(.system(size: 33, weight: .black, design: .rounded)).italic()
            Text("LINK").font(.system(size: 11, weight: .heavy, design: .monospaced)).tracking(2)
                .padding(.leading, 2).padding(5)
                .overlay(RoundedRectangle(cornerRadius: 5).stroke(lineWidth: 1.5)).padding(.top, 4)
            Spacer()
            HStack(spacing: 5) {
                ForEach(0..<7, id: \.self) { _ in
                    Capsule().fill(deep).frame(width: 5, height: 27)
                        .shadow(color: mint.opacity(0.35), radius: 0, y: 1)
                }
            }.accessibilityHidden(true)
        }.foregroundStyle(paper)
    }
    private var connection: some View {
        VStack(alignment: .leading, spacing: 11) {
            HStack {
                Circle().fill(linked ? mint : radio.mode == .off ? paper.opacity(0.45) : amber)
                    .frame(width: 10,height: 10).overlay(Circle().stroke(deep, lineWidth: 1.5))
                Text(heading).font(.system(size: 17, weight: .bold, design: .rounded))
                    .lineLimit(1).minimumScaleFactor(0.75)
                Spacer()
                Button(radio.mode == .off ? "Find TV" : linked ? "Disconnect" : "Cancel") {
                    if radio.mode == .off { radio.scan() } else { radio.close() }
                }.buttonStyle(KeyStyle(fill: radio.mode == .off ? amber : paper))
            }
            Text(help).font(.system(size: 15, weight: .medium, design: .rounded))
                .foregroundStyle(paper.opacity(0.93)).fixedSize(horizontal: false, vertical: true)
            ForEach(radio.nearby.filter { _ in radio.mode == .finding }) { row in
                Button { radio.connect(row) } label: {
                    HStack { Image(systemName: "tv"); Text(row.name); Spacer(); Image(systemName: "chevron.right") }
                }.buttonStyle(KeyStyle(fill: mint))
            }
            if !radio.message.isEmpty {
                Text(radio.message).font(.system(size: 15, weight: .medium)).foregroundStyle(amber)
                    .fixedSize(horizontal: false, vertical: true)
            }
        }.foregroundStyle(paper).padding(.horizontal, 2)
    }
    private var dial: some View {
        VStack(spacing: 12) {
            HStack {
                Text(radio.loading ? "READING FILE" : radio.playing ? "ON AIR" : radio.active ? "BUFFERING" : "LOCAL AUDIO")
                    .foregroundStyle(radio.playing ? poppy : pine)
                Spacer()
                Text("MONO  /  16 kHz").foregroundStyle(pine.opacity(0.8))
            }.font(.system(size: 11, weight: .bold, design: .monospaced)).tracking(1)
            Text(radio.clip?.title ?? "No track selected")
                .font(.system(size: 23, weight: .bold, design: .rounded))
                .lineLimit(1).truncationMode(.middle).frame(maxWidth: .infinity,alignment: .leading)
            GeometryReader { geo in
                let width = geo.size.width
                let progress = Double(block) / Double(max(1,total))
                ZStack(alignment: .topLeading) {
                    Path { p in
                        p.move(to: .init(x: 0, y: 5))
                        p.addLine(to: .init(x: width, y: 5))
                        for i in 0...60 {
                            let x = width*CGFloat(i)/60
                            p.move(to: CGPoint(x: x, y: 5))
                            p.addLine(to: CGPoint(x: x, y: i%10 == 0 ? 30 : i%5 == 0 ? 24 : 16))
                        }
                    }.stroke(deep, lineWidth: 1.25)
                    Capsule().fill(poppy).frame(width: 4, height: 36)
                        .position(x: width*progress,y: 19)
                }
                .frame(width: width,height: 44)
                .contentShape(Rectangle())
                .gesture(DragGesture(minimumDistance: 0)
                    .onChanged { value in
                        if total > 0 { drag = max(0,min(1,value.location.x/max(width,1)))*Double(total) }
                    }.onEnded { _ in
                        if drag != nil { radio.seek(block); drag = nil }
                    })
            }.frame(height: 44)
                .accessibilityElement().accessibilityLabel("Playback position").accessibilityValue(time(block))
                .accessibilityAdjustableAction { direction in
                    radio.seek(max(0,min(total,block+(direction == .increment ? 250 : -250))))
                }
            HStack {
                Text(time(block)).font(.system(size: 29,weight: .bold,design: .monospaced))
                Spacer()
                Text(time(total)).font(.system(size: 18,weight: .medium,design: .monospaced))
            }.padding(.top,-10)
        }
        .foregroundStyle(deep).padding(20)
        .background(LinearGradient(colors: [paper,Color(red: 0.96,green: 0.862,blue: 0.644)],
                                   startPoint: .top,endPoint: .bottom),in: RoundedRectangle(cornerRadius: 24))
        .overlay(RoundedRectangle(cornerRadius: 24).strokeBorder(deep,lineWidth: 5))
        .shadow(color: mint.opacity(0.32),radius: 0,y: 1)
    }
    private var transport: some View {
        HStack(spacing: 30) {
            Button { radio.seek(max(0,block-750)) } label: {
                Image(systemName: "gobackward.15").font(.system(size: 23,weight: .semibold)).frame(height: 54)
            }.accessibilityLabel("Back 15 seconds")
            Button { radio.toggle() } label: {
                Image(systemName: radio.active ? "pause.fill" : "play.fill")
                    .font(.system(size: 28,weight: .medium)).frame(width: 48,height: 76)
                    .offset(x: radio.active ? 0 : 2)
            }.buttonStyle(KeyStyle(fill: amber,corner: 38))
                .disabled(!linked).accessibilityLabel(radio.active ? "Pause" : "Play")
            Button { radio.seek(min(total,block+750)) } label: {
                Image(systemName: "goforward.15").font(.system(size: 23,weight: .semibold)).frame(height: 54)
            }.accessibilityLabel("Forward 15 seconds")
        }
        .buttonStyle(KeyStyle(fill: paper,corner: 28))
        .disabled(radio.clip == nil || radio.loading)
    }
    var body: some View {
        ScrollView {
            VStack(spacing: 26) {
                nameplate
                connection
                dial
                transport
                HStack(spacing: 12) {
                    Button { pick = true } label: {
                        Label("Choose file",systemImage:"folder").frame(maxWidth: .infinity)
                    }.buttonStyle(KeyStyle(fill: mint))
                    Button { radio.test() } label: {
                        Label("Test speaker",systemImage:"speaker.wave.2").frame(maxWidth: .infinity)
                    }.buttonStyle(KeyStyle()).disabled(!linked)
                }.disabled(radio.loading)
                Text("For Spotify or Apple Music, use USB speaker on the TV.")
                    .font(.system(size: 13,weight: .medium,design: .rounded))
                    .multilineTextAlignment(.center).foregroundStyle(paper.opacity(0.8))
                    .padding(.horizontal,10)
            }.padding(.horizontal,22).padding(.vertical,29)
        }
        .background(pine.ignoresSafeArea())
        .preferredColorScheme(.dark)
        .fileImporter(isPresented:$pick,allowedContentTypes:[.audio]) { result in
            switch result {
            case .success(let url): radio.choose(url)
            case .failure: radio.message = "Choose an audio file saved on this device."
            }
        }
    }
}
