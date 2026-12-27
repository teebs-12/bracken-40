// draw: turns the skin drawing code into a picture or a skin folder, on a Mac.
//   draw <page.html?look=a> <out.png>             the finished picture
//   draw <page.html?look=a&export=1> <out folder>  a skin: background.png, knob and socket pictures, skin.json
// Build: swiftc -O -o draw draw.swift
import Cocoa
import WebKit
let a = CommandLine.arguments
let parts = a[1].split (separator: "?", maxSplits: 1).map (String.init)
let page = URL (fileURLWithPath: parts[0]), query = parts.count > 1 ? parts[1] : "", out = URL (fileURLWithPath: a[2])
let exporting = query.contains ("export=1")
final class D: NSObject, WKNavigationDelegate {
    var tries = 0
    func webView (_ w: WKWebView, didFinish n: WKNavigation!) { poll (w) }
    func poll (_ w: WKWebView) {
        w.evaluateJavaScript ("window.__err ? 'ERR ' + window.__err : (window.__done ? 'done' : 'wait')") { r, _ in
            let s = r as? String ?? "wait"
            if s.hasPrefix ("ERR") { print (s); exit (1) }
            if s == "wait" { self.tries += 1; if self.tries > 600 { print ("timed out"); exit (2) }; DispatchQueue.main.asyncAfter (deadline: .now() + 0.1) { self.poll (w) }; return }
            if exporting { self.saveSkin (w) } else { self.savePicture (w) }
        }
    }
    func data (_ url: String) -> Data? { guard let i = url.firstIndex (of: ",") else { return nil }; return Data (base64Encoded: String (url[url.index (after: i)...])) }
    func savePicture (_ w: WKWebView) {
        w.evaluateJavaScript ("document.getElementById('c').toDataURL('image/png')") { r, _ in
            guard let s = r as? String, let d = self.data (s) else { print ("no picture"); exit (1) }
            try! d.write (to: out); print ("saved", out.lastPathComponent); exit (0)
        }
    }
    func saveSkin (_ w: WKWebView) {
        w.evaluateJavaScript ("window.__result") { r, _ in
            guard let s = r as? String, var skin = try? JSONSerialization.jsonObject (with: Data (s.utf8)) as? [String: Any], let files = skin["files"] as? [String: String] else { print ("no skin"); exit (1) }
            try? FileManager.default.createDirectory (at: out, withIntermediateDirectories: true)
            for (name, url) in files { guard let d = self.data (url) else { print ("bad file", name); exit (1) }; try! d.write (to: out.appendingPathComponent (name)) }
            skin["files"] = files.keys.sorted()
            let json = try! JSONSerialization.data (withJSONObject: skin, options: [.prettyPrinted, .sortedKeys]); try! json.write (to: out.appendingPathComponent ("skin.json"))
            print ("saved skin with", files.count, "pictures in", out.lastPathComponent); exit (0)
        }
    }
}
let app = NSApplication.shared; app.setActivationPolicy (.prohibited)
let c = WKWebViewConfiguration(); c.websiteDataStore = .nonPersistent()
let w = WKWebView (frame: NSRect (x: 0, y: 0, width: 1800, height: 1120), configuration: c), d = D()
w.navigationDelegate = d
var comps = URLComponents (url: page, resolvingAgainstBaseURL: false)!; comps.query = query.isEmpty ? nil : query
w.loadFileURL (comps.url!, allowingReadAccessTo: page.deletingLastPathComponent().deletingLastPathComponent())
DispatchQueue.main.asyncAfter (deadline: .now() + 120) { print ("timed out"); exit (2) }
app.run()
