import XCTest
@testable import NusantaraMobile

final class NativeNetworkSecurityTests: XCTestCase {
    func testAcceptsWellFormedSha256SpkiPin() throws {
        let pin = "sha256/" + Data(repeating: 0, count: 32).base64EncodedString()
        let security = try NativeNetworkSecurity(hostPins: ["api.example.com": [pin]])
        XCTAssertNotNil(security.session)
    }

    func testRejectsMalformedPin() {
        XCTAssertThrowsError(try NativeNetworkSecurity(hostPins: ["api.example.com": ["sha256/not-a-pin"]]))
    }

    func testRejectsWildcardHostname() {
        let pin = "sha256/" + Data(repeating: 0, count: 32).base64EncodedString()
        XCTAssertThrowsError(try NativeNetworkSecurity(hostPins: ["*.example.com": [pin]]))
    }

    func testRejectsEmptyPinSet() {
        XCTAssertThrowsError(try NativeNetworkSecurity(hostPins: ["api.example.com": []]))
    }

    func testAllowsSameOriginHttpsRedirect() throws {
        let security = try NativeNetworkSecurity(hostPins: [:])
        XCTAssertTrue(security.allowsRedirect(
            from: URL(string: "https://api.example.com/v1/start"),
            to: URL(string: "https://api.example.com/v1/next")))
        XCTAssertTrue(security.allowsRedirect(
            from: URL(string: "https://api.example.com/start"),
            to: URL(string: "https://api.example.com:443/next")))
    }

    func testRejectsCrossHostRedirect() throws {
        let security = try NativeNetworkSecurity(hostPins: [:])
        XCTAssertFalse(security.allowsRedirect(
            from: URL(string: "https://api.example.com/start"),
            to: URL(string: "https://other.example.com/next")))
    }

    func testRejectsHttpsDowngradeAndNonHttpsRedirects() throws {
        let security = try NativeNetworkSecurity(hostPins: [:])
        XCTAssertFalse(security.allowsRedirect(
            from: URL(string: "https://api.example.com/start"),
            to: URL(string: "http://api.example.com/next")))
        XCTAssertFalse(security.allowsRedirect(
            from: URL(string: "http://api.example.com/start"),
            to: URL(string: "http://api.example.com/next")))
    }

    func testRejectsRedirectWithCredentialsOrInvalidPort() throws {
        let security = try NativeNetworkSecurity(hostPins: [:])
        XCTAssertFalse(security.allowsRedirect(
            from: URL(string: "https://api.example.com/start"),
            to: URL(string: "https://user:secret@api.example.com/next")))
        XCTAssertFalse(security.allowsRedirect(
            from: URL(string: "https://api.example.com/start"),
            to: URL(string: "https://api.example.com:70000/next")))
    }
}
