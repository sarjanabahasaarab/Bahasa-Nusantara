/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * NUSANTARA OS - Phase 217: tautkan splash Android ke aset native yang tersedia.
 */
import { SpesifikasiSplashScreen } from '../types';

const WARNA_BAWAAN = '#10182D';
const NAMA_ASET_LOGO_BAWAAN = 'NusantaraOSMark';

function warnaHexKeRgb(warna: string): { merah: string; hijau: string; biru: string } {
  if (!/^#[0-9A-Fa-f]{6}$/.test(warna)) {
    throw new Error('Warna splash harus menggunakan format #RRGGBB.');
  }
  const kanal = (awal: number) =>
    (parseInt(warna.slice(awal, awal + 2), 16) / 255)
      .toFixed(6).replace(/0+$/, '').replace(/\.$/, '');
  return { merah: kanal(1), hijau: kanal(3), biru: kanal(5) };
}

function validasiNamaAsetLogo(nama: string): string {
  if (!/^[A-Za-z][A-Za-z0-9_]*$/.test(nama)) {
    throw new Error('Nama aset logo iOS tidak valid.');
  }
  return nama;
}

export class SplashManager {
  public static buatXmlAndroidSplashScreen(spesifikasi: SpesifikasiSplashScreen): string {
    const warnaLatar = spesifikasi.warnaLatar || WARNA_BAWAAN;
    warnaHexKeRgb(warnaLatar);
    return `<?xml version="1.0" encoding="utf-8"?>
<resources>
    <!-- Menggunakan aset foreground resmi yang tersedia pada proyek native Android. -->
    <style name="Theme.NusantaraMobile.Starting" parent="Theme.SplashScreen">
        <item name="windowSplashScreenBackground">${warnaLatar}</item>
        <item name="windowSplashScreenAnimatedIcon">@drawable/nusantara_os_icon_foreground</item>
        <item name="postSplashScreenTheme">@style/Theme.NusantaraMobile</item>
    </style>
</resources>`;
  }

  public static buatStoryboardIOSLaunchScreen(
    warnaLatar: string = WARNA_BAWAAN,
    namaAsetLogo: string = NAMA_ASET_LOGO_BAWAAN
  ): string {
    const rgb = warnaHexKeRgb(warnaLatar);
    const asetLogo = validasiNamaAsetLogo(namaAsetLogo);
    return `<?xml version="1.0" encoding="UTF-8"?>
<document type="com.apple.InterfaceBuilder3.CocoaTouch.Storyboard.XIB" version="3.0" toolsVersion="21507" targetRuntime="iOS.CocoaTouch" propertyAccessControl="none" useAutolayout="YES" launchScreen="YES" useTraitCollections="YES" useSafeAreas="YES" colorMatched="YES" initialViewController="01J-lp-oVM">
    <device id="retina6_12" orientation="portrait" appearance="light"/>
    <dependencies>
        <plugIn identifier="com.apple.InterfaceBuilder.IBCocoaTouchPlugin" version="21505"/>
        <capability name="Safe area layout guides" minToolsVersion="9.0"/>
        <capability name="documents saved in the Xcode 8 format" minToolsVersion="8.0"/>
    </dependencies>
    <scenes>
        <scene sceneID="EHf-IW-A2E">
            <objects>
                <viewController id="01J-lp-oVM" sceneMemberID="viewController">
                    <view key="view" contentMode="scaleToFill" id="Ze5-6b-2t3">
                        <rect key="frame" x="0.0" y="0.0" width="393" height="852"/>
                        <autoresizingMask key="autoresizingMask" widthSizable="YES" heightSizable="YES"/>
                        <subviews>
                            <imageView userInteractionEnabled="NO" contentMode="scaleAspectFit" image="${asetLogo}" translatesAutoresizingMaskIntoConstraints="NO" id="nusantara-splash-mark">
                                <rect key="frame" x="124.5" y="354" width="144" height="144"/>
                                <accessibility key="accessibilityConfiguration" label="Lambang resmi NUSANTARA OS"/>
                            </imageView>
                        </subviews>
                        <viewLayoutGuide key="safeArea" id="Bcu-3y-fUS"/>
                        <color key="backgroundColor" red="${rgb.merah}" green="${rgb.hijau}" blue="${rgb.biru}" alpha="1" colorSpace="custom" customColorSpace="sRGB"/>
                        <constraints>
                            <constraint firstItem="nusantara-splash-mark" firstAttribute="centerX" secondItem="Ze5-6b-2t3" secondAttribute="centerX" id="nusantara-splash-center-x"/>
                            <constraint firstItem="nusantara-splash-mark" firstAttribute="centerY" secondItem="Ze5-6b-2t3" secondAttribute="centerY" id="nusantara-splash-center-y"/>
                            <constraint firstItem="nusantara-splash-mark" firstAttribute="width" constant="144" id="nusantara-splash-width"/>
                            <constraint firstItem="nusantara-splash-mark" firstAttribute="height" constant="144" id="nusantara-splash-height"/>
                        </constraints>
                    </view>
                </viewController>
                <placeholder placeholderIdentifier="IBFirstResponder" id="iYj-Kq-Ea1" userLabel="First Responder" sceneMemberID="firstResponder"/>
            </objects>
            <point key="canvasLocation" x="53" y="375"/>
        </scene>
    </scenes>
    <resources>
        <image name="${asetLogo}" width="512" height="512"/>
    </resources>
</document>`;
  }
}
