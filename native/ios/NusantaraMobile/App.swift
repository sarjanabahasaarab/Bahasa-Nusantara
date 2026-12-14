import SwiftUI
import UIKit

@main
struct NusantaraMobileApp: App {
    @UIApplicationDelegateAdaptor(NusantaraAppDelegate.self) private var appDelegate
    var body: some Scene {
        WindowGroup {
            ContentView()
        }
    }
}

struct ContentView: View {
    var body: some View {
        VStack(spacing: 16) {
            Image("NusantaraOSMark")
                .resizable()
                .scaledToFit()
                .frame(width: 112, height: 112)
                .accessibilityLabel("Ikon NUSANTARA OS")
            Text("NUSANTARA")
                .font(.largeTitle).bold()
            Text("Native iOS host — simulator lifecycle verification")
                .multilineTextAlignment(.center)
        }
        .padding(32)
        .accessibilityIdentifier("nusantara-native-host")
    }
}
