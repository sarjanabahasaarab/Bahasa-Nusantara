/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Phase 216 — Kontrak identitas splash mobile.
 */
import assert from 'node:assert/strict';
import { SplashManager } from '../../src/mobile/distribution/assets/SplashManager';

const android = SplashManager.buatXmlAndroidSplashScreen({ warnaLatar: '#10182D' });
assert.match(android, /windowSplashScreenBackground">#10182D</);
assert.match(android, /windowSplashScreenAnimatedIcon">@drawable\/ic_splash_logo</);

const ios = SplashManager.buatStoryboardIOSLaunchScreen('#10182D');
assert.match(ios, /launchScreen="YES"/);
assert.match(ios, /image="NusantaraOSMark"/);
assert.match(ios, /label="Lambang resmi NUSANTARA OS"/);
assert.match(ios, /red="0\.062745" green="0\.094118" blue="0\.176471"/);
assert.match(ios, /scaleAspectFit/);
assert.match(ios, /nusantara-splash-center-x/);
assert.match(ios, /nusantara-splash-center-y/);

const custom = SplashManager.buatStoryboardIOSLaunchScreen('#D6A84F', 'NusantaraLogoUtama');
assert.match(custom, /image="NusantaraLogoUtama"/);
assert.match(custom, /red="0\.839216" green="0\.658824" blue="0\.309804"/);
assert.throws(() => SplashManager.buatStoryboardIOSLaunchScreen('red"><script>'), /format #RRGGBB/);
assert.throws(() => SplashManager.buatXmlAndroidSplashScreen({ warnaLatar: '#123' }), /format #RRGGBB/);
assert.throws(() => SplashManager.buatStoryboardIOSLaunchScreen('#10182D', 'Logo" onload="x'), /Nama aset logo iOS tidak valid/);

console.log('Phase 216: splash Android/iOS identity contracts passed.');
