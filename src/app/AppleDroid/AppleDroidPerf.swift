// SPDX-License-Identifier: GPL-2.0-or-later
import QuartzCore
import SwiftUI
import UIKit

/// AppleDroid's own performance switches (v0.2), global where the per-game settings are per game:
/// the FPS readout master toggle, an FPS cap for the display link, and a battery saver that caps
/// both. Stored in UserDefaults; read at launch/presentation time, so a change applies to the
/// next game started (the cap also applies live to the classic screen's display link).
enum AppleDroidPerf {
    static let overlayKey = "appledroid.fpsOverlay"
    static let capKey = "appledroid.fpsCap"
    static let batterySaverKey = "appledroid.batterySaver"

    /// Master switch for the in-game FPS readout. The per-game "Performance readout" still
    /// applies on top of this; either one off hides it.
    static var overlayOn: Bool {
        UserDefaults.standard.object(forKey: overlayKey) as? Bool ?? true
    }

    /// 0 = unlimited, otherwise 30, 60 or 120.
    static var fpsCap: Int {
        UserDefaults.standard.integer(forKey: capKey)
    }

    static var batterySaver: Bool {
        UserDefaults.standard.bool(forKey: batterySaverKey)
    }

    /// The cap that actually applies: battery saver never lets a game present faster than 30,
    /// and a phone already thermal-throttling (serious/critical) is capped the same way so a
    /// long session degrades to a steady 30 instead of oscillating. This only paces our own
    /// presentation; it does not touch GPU clocks or iOS thermal policy.
    static var effectiveCap: Int {
        let cap = fpsCap
        let hot = ProcessInfo.processInfo.thermalState == .serious
            || ProcessInfo.processInfo.thermalState == .critical
        if batterySaver || hot { return cap == 0 ? 30 : min(cap, 30) }
        return cap
    }

    /// Display-link range for a cap. Unlimited (0) must not silently keep a
    /// 60 ceiling: it asks for the fastest the panel offers (the system
    /// clamps to the real refresh rate). 60 is an explicit cap.
    static func frameRateRange(cap: Int) -> CAFrameRateRange {
        switch cap {
        case 30: return CAFrameRateRange(minimum: 30, maximum: 30, preferred: 30)
        case 60: return CAFrameRateRange(minimum: 30, maximum: 60, preferred: 60)
        case 120: return CAFrameRateRange(minimum: 60, maximum: 120, preferred: 120)
        default: return CAFrameRateRange(minimum: 30, maximum: 120, preferred: 120)
        }
    }

    /// Resolution scale with battery saver applied: never more than 1.5 pixels per point.
    /// A thermal-throttling phone gets the same ceiling at next launch.
    static func effectiveScale(_ scale: CGFloat) -> CGFloat {
        let hot = ProcessInfo.processInfo.thermalState == .serious
            || ProcessInfo.processInfo.thermalState == .critical
        return (batterySaver || hot) ? min(scale, 1.5) : scale
    }
}

/// Saves a picture of the whole screen to Photos. The game bars call this; the bar itself is
/// in the picture, which is honest — Hide first for a clean shot.
enum AppleDroidScreenshot {
    @MainActor static func capture() -> Bool {
        guard let window = UIApplication.shared.connectedScenes
            .compactMap({ $0 as? UIWindowScene })
            .flatMap(\.windows)
            .first(where: \.isKeyWindow) else { return false }
        let renderer = UIGraphicsImageRenderer(bounds: window.bounds)
        let image = renderer.image { _ in
            window.drawHierarchy(in: window.bounds, afterScreenUpdates: false)
        }
        UIImageWriteToSavedPhotosAlbum(image, nil, nil, nil)
        AppleDroidLog.log("ui", "screenshot saved to Photos")
        return true
    }
}

// MARK: - Storage

/// What AppleDroid keeps on the phone, and a way to clear only the disposable part.
/// Games, their saves and downloads are never touched by the cleaner.
struct StorageSettings: View {
    @State private var rows: [(String, Int64)] = []
    @State private var measuring = true
    @State private var confirmClear = false
    @State private var cleared: String?

    private var cacheBytes: Int64 { rows.first { $0.0 == "Cache" }?.1 ?? 0 }

    var body: some View {
        AppleDroidForm {
            Section {
                if measuring {
                    HStack(spacing: 10) { ProgressView(); Text("Measuring…").foregroundStyle(.secondary) }
                } else {
                    ForEach(Array(rows.enumerated()), id: \.offset) { _, row in
                        LabeledContent(row.0, value: Self.text(row.1))
                    }
                }
            } header: {
                Text("On This iPhone")
            } footer: {
                Text("Games and saves are your installed apps and everything they kept. Cache is temporary files AppleDroid can make again.")
            }

            Section {
                Button(role: .destructive) { confirmClear = true } label: {
                    Label("Clear Cache", systemImage: "trash")
                }
                .disabled(measuring || cacheBytes == 0)
            } footer: {
                if let cleared { Text(cleared) }
                else { Text("Deletes only cache and temporary files. Games, saves and downloads stay.") }
            }
        }
        .appleDroidForm()
        .navigationTitle("Storage")
        .task { await measure() }
        .confirmationDialog("Clear AppleDroid's cache?", isPresented: $confirmClear, titleVisibility: .visible) {
            Button("Clear Cache", role: .destructive) { clear() }
            Button("Cancel", role: .cancel) { }
        } message: {
            Text("About \(Self.text(cacheBytes)) of temporary files go. Games and saves are not touched.")
        }
    }

    private static func text(_ bytes: Int64) -> String {
        bytes == 0 ? "nothing" : ByteCountFormatter.string(fromByteCount: bytes, countStyle: .file)
    }

    private func measure() async {
        measuring = true
        rows = await Task.detached(priority: .utility) { Self.measureAll() }.value
        measuring = false
    }

    private func clear() {
        Task {
            let freed = await Task.detached(priority: .utility) { () -> Int64 in
                var freed: Int64 = 0
                for dir in Self.cacheDirs {
                    freed += Self.size(of: dir)
                    let items = (try? FileManager.default.contentsOfDirectory(at: dir, includingPropertiesForKeys: nil)) ?? []
                    for item in items { try? FileManager.default.removeItem(at: item) }
                }
                return freed
            }.value
            cleared = "Cleared \(Self.text(freed))."
            AppleDroidLog.log("ui", "storage: cleared cache, \(freed) bytes")
            await measure()
        }
    }

    private static var cacheDirs: [URL] {
        [FileManager.default.urls(for: .cachesDirectory, in: .userDomainMask)[0],
         FileManager.default.temporaryDirectory]
    }

    private static func measureAll() -> [(String, Int64)] {
        let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
        let support = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
        return [
            ("Games & Saves", size(of: TranslationLayer.root)),
            ("Shared Storage", size(of: docs.appendingPathComponent("Shared Storage", isDirectory: true))),
            ("Downloads", size(of: support.appendingPathComponent("Downloads", isDirectory: true))),
            ("Cache", cacheDirs.reduce(0) { $0 + size(of: $1) }),
        ]
    }

    private static func size(of dir: URL) -> Int64 {
        var bytes: Int64 = 0
        let walker = FileManager.default.enumerator(at: dir, includingPropertiesForKeys: [.fileSizeKey, .isRegularFileKey])
        while let url = walker?.nextObject() as? URL {
            let values = try? url.resourceValues(forKeys: [.fileSizeKey, .isRegularFileKey])
            if values?.isRegularFile == true { bytes += Int64(values?.fileSize ?? 0) }
        }
        return bytes
    }
}
