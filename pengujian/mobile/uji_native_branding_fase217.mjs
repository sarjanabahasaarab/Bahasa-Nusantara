import assert from 'node:assert/strict';
import { readFileSync, existsSync } from 'node:fs';

const read = (path) => readFileSync(path, 'utf8');
const manifest = read('native/android/app/src/main/AndroidManifest.xml');
const androidStyles = read('native/android/app/src/main/res/values/styles.xml');
const androidSplash = read('native/android/app/src/main/res/drawable/nusantara_splash_background.xml');
const mainActivity = read('native/android/app/src/main/java/id/nusantara/mobile/MainActivity.java');
const gradle = read('native/android/app/build.gradle');
const iosProject = read('native/ios/project.yml');
const iosStoryboard = read('native/ios/NusantaraMobile/LaunchScreen.storyboard');
const iosContents = JSON.parse(read('native/ios/NusantaraMobile/Assets.xcassets/NusantaraOSMark.imageset/Contents.json'));
const iosSvg = read('native/ios/NusantaraMobile/Assets.xcassets/NusantaraOSMark.imageset/NusantaraOSMark.svg');
const splashManager = read('src/mobile/distribution/assets/SplashManager.ts');

assert.match(manifest, /android:theme="@style\/Theme\.NusantaraMobile\.Starting"/);
assert.match(androidStyles, /parent="Theme\.SplashScreen"/);
assert.match(androidStyles, /windowSplashScreenBackground/);
assert.match(androidStyles, /@drawable\/nusantara_os_icon_foreground/);
assert.match(androidStyles, /postSplashScreenTheme/);
assert.doesNotMatch(androidSplash, /<bitmap|@drawable\\/nusantara_os_icon_foreground/);
assert.match(androidSplash, /@drawable\/nusantara_os_icon_foreground/);
assert.ok(existsSync('native/android/app/src/main/res/drawable-nodpi/nusantara_os_icon_foreground.jpg'));
assert.match(mainActivity, /SplashScreen\.installSplashScreen\(this\);[\s\S]*super\.onCreate\(state\)/);
assert.match(gradle, /androidx\.core:core-splashscreen:1\.0\.1/);
assert.match(splashManager, /@drawable\/nusantara_os_icon_foreground/);

assert.match(iosProject, /INFOPLIST_KEY_UILaunchStoryboardName: LaunchScreen/);
assert.doesNotMatch(iosProject, /INFOPLIST_KEY_UILaunchScreen_Generation/);
assert.match(iosStoryboard, /launchScreen="YES"/);
assert.match(iosStoryboard, /sceneMemberID="firstResponder"/);
assert.match(splashManager, /sceneMemberID="firstResponder"/);
assert.match(iosStoryboard, /image="NusantaraOSMark"/);
assert.match(iosStoryboard, /red="0\.062745" green="0\.094118" blue="0\.176471"/);
assert.equal(iosContents.images[0].filename, 'NusantaraOSMark.svg');
assert.match(iosSvg, /Lambang NUSANTARA OS/);
assert.match(iosSvg, /#10182d/i);

console.log('Phase 217: native Android/iOS branding assets and splash wiring passed.');
