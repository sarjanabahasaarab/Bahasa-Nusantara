import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';

const component = readFileSync('src/desktop/NusantaraDesktop.tsx', 'utf8');
const styles = readFileSync('src/desktop/NusantaraDesktop.css', 'utf8');
const entry = readFileSync('src/main.tsx', 'utf8');
for (const token of ['NUSANTARA','openApp','setStartOpen','setQuickOpen','maximized','minimized','moveWindow','renderContent']) assert.ok(component.includes(token), token);
for (const token of ['.nd-dock','.nd-start','.nd-window','.nd-files','.nd-terminal','.nd-settings','@media']) assert.ok(styles.includes(token), token);
assert.ok(entry.includes("get('mode') === 'desktop'"));
assert.ok(entry.includes('<App />'));
console.log('Phase 224 desktop shell source contract: PASS');

const launcher = component.slice(component.indexOf('const apps:'), component.indexOf('const initialWindows'));
for (const token of ['Perkantoran','Internet','Multimedia','Grafik & Desain','Pengembangan','Sistem','Pengaturan','Bantuan','Lembar Kerja','Presentasi','Pusat Bantuan']) assert.ok(launcher.includes(token), token);
for (const token of ['appCategories','visibleApps','matchesSearch','matchesCategory','nd-start-categories','nd-empty-apps']) assert.ok(component.includes(token), token);
for (const token of ['.nd-start-body','.nd-start-categories','.nd-start-results','@media(max-width:700px)']) assert.ok(styles.includes(token), token);
console.log('Phase 588 categorized application launcher source contract: PASS');

for (const token of ['bacaInventarisAplikasiNative','nativeApplications','nativeInventoryMessage','nativeInventoryRefresh','visibleNativeApps','Terpasang','nd-native-app-list','nd-native-app-note']) assert.ok(component.includes(token), token);
for (const token of ['.nd-native-app-toolbar','.nd-native-app-item','.nd-native-app-note']) assert.ok(styles.includes(token), token);
console.log('Phase 589 native installed-app inventory launcher contract: PASS');
