import Foundation
import Combine
import UIKit
import UserNotifications

/// Native APNs registration lifecycle for the NUSANTARA iOS host.
/// Receives the actual APNs device token; never fabricates one.
@MainActor
public final class NativePushManager: NSObject, ObservableObject {
    public static let shared = NativePushManager()
    @Published public private(set) var deviceToken: String?
    @Published public private(set) var authorizationGranted = false
    private var pendingRegistration: ((Result<String, Error>) -> Void)?

    private override init() {
        super.init()
        UNUserNotificationCenter.current().delegate = self
    }

    public func register(completion: @escaping (Result<String, Error>) -> Void) {
        guard pendingRegistration == nil else {
            completion(.failure(NSError(domain: "NusantaraAPNs", code: 1,
                userInfo: [NSLocalizedDescriptionKey: "Pendaftaran APNs sedang berlangsung."])))
            return
        }
        pendingRegistration = completion
        UNUserNotificationCenter.current().requestAuthorization(options: [.alert, .badge, .sound]) { [weak self] granted, error in
            Task { @MainActor in
                guard let self else { return }
                if let error {
                    self.finish(.failure(error))
                    return
                }
                guard granted else {
                    self.authorizationGranted = false
                    self.finish(.failure(NSError(domain: "NusantaraAPNs", code: 2,
                        userInfo: [NSLocalizedDescriptionKey: "Izin notifikasi ditolak pengguna."])))
                    return
                }
                self.authorizationGranted = true
                UIApplication.shared.registerForRemoteNotifications()
            }
        }
    }

    /// APNs has no client API to delete a device token from Apple's service.
    /// This only unregisters this app installation locally.
    public func unregisterLocally() {
        UIApplication.shared.unregisterForRemoteNotifications()
        deviceToken = nil
    }

    fileprivate func didRegister(deviceToken data: Data) {
        let token = data.map { String(format: "%02x", $0) }.joined()
        guard !token.isEmpty else {
            finish(.failure(NSError(domain: "NusantaraAPNs", code: 3,
                userInfo: [NSLocalizedDescriptionKey: "APNs mengembalikan token kosong."])))
            return
        }
        deviceToken = token
        finish(.success(token))
    }

    fileprivate func didFailToRegister(error: Error) {
        finish(.failure(error))
    }

    private func finish(_ result: Result<String, Error>) {
        let callback = pendingRegistration
        pendingRegistration = nil
        callback?(result)
    }
}

extension NativePushManager: UNUserNotificationCenterDelegate {
    public nonisolated func userNotificationCenter(
        _ center: UNUserNotificationCenter,
        willPresent notification: UNNotification,
        withCompletionHandler completionHandler: @escaping (UNNotificationPresentationOptions) -> Void
    ) {
        completionHandler([.banner, .sound, .badge])
    }
}

@MainActor
public final class NusantaraAppDelegate: NSObject, UIApplicationDelegate {
    public func application(
        _ application: UIApplication,
        didRegisterForRemoteNotificationsWithDeviceToken deviceToken: Data
    ) {
        NativePushManager.shared.didRegister(deviceToken: deviceToken)
    }

    public func application(
        _ application: UIApplication,
        didFailToRegisterForRemoteNotificationsWithError error: Error
    ) {
        NativePushManager.shared.didFailToRegister(error: error)
    }
}
