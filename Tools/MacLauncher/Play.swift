import AppKit

// The Dock pins this app. Resolve the release shortcut on each launch so a
// saved Dock bookmark can never turn into a bookmark for an older package.
@main
struct Play {
    static func resolve(_ folder: URL) throws -> URL {
        let link = folder.appendingPathComponent("Yonderwood.app")
        let game = link.resolvingSymlinksInPath()
        let builds = folder.appendingPathComponent("Yonderwood Builds").resolvingSymlinksInPath()
        guard game.lastPathComponent == "Yonderwood.app",
              game.deletingLastPathComponent().deletingLastPathComponent().path == builds.path,
              Bundle(url: game)?.bundleIdentifier == "local.yonderwood.farm",
              FileManager.default.isExecutableFile(atPath: game.appendingPathComponent("Contents/MacOS/Yonderwood").path)
        else { throw CocoaError(.fileNoSuchFile) }
        return game
    }

    static func fail(_ error: Error) -> Never {
        if CommandLine.arguments.contains("--check-target") {
            FileHandle.standardError.write(Data((error.localizedDescription + "\n").utf8))
        } else {
            let alert = NSAlert()
            alert.messageText = "Yonderwood couldn’t open"
            alert.informativeText = "Check the Yonderwood shortcut in your home Applications folder. " + error.localizedDescription
            alert.runModal()
        }
        exit(1)
    }

    static func main() {
        let folder = FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent("Applications")
        do {
            let game = try resolve(folder)
            if CommandLine.arguments.contains("--check-target") {
                print(game.path)
                return
            }
            let app = NSApplication.shared
            let launch = NSWorkspace.OpenConfiguration()
            launch.activates = true
            launch.createsNewApplicationInstance = false
            NSWorkspace.shared.openApplication(at: game, configuration: launch) { _, error in
                if let error { fail(error) }
                app.terminate(nil)
            }
            app.run()
        } catch { fail(error) }
    }
}
