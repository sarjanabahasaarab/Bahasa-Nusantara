import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
import { hitungEkspresi } from '../../src/desktop/apps/AplikasiKalkulator';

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

const calculator = readFileSync('src/desktop/apps/AplikasiKalkulator.tsx','utf8');
const calendar = readFileSync('src/desktop/apps/AplikasiKalender.tsx','utf8');
const documentApp = readFileSync('src/desktop/apps/AplikasiCatatan.tsx','utf8');
const media = readFileSync('src/desktop/apps/AplikasiMediaLokal.tsx','utf8');
for (const [expression, expected] of [['2+3*4',14],['(2+3)*4',20],['-5+12',7],['17%5',2],['0.5*8',4]] as const) assert.equal(hitungEkspresi(expression),expected);
assert.throws(()=>hitungEkspresi('8/0'),/nol/);
assert.throws(()=>hitungEkspresi('2+'),/valid/);
assert.throws(()=>hitungEkspresi('1+2x'),/valid/);
for (const token of ['localStorage','nusantara-calendar-agenda-v1','Bulan sebelumnya','Bulan berikutnya']) assert.ok(calendar.includes(token),token);
for (const token of ['localStorage','nusantara-document-v1','Simpan','Perubahan belum disimpan']) assert.ok(documentApp.includes(token),token);
for (const token of ['URL.createObjectURL','URL.revokeObjectURL','audio','video','gambar']) assert.ok(media.includes(token),token);
for (const token of ['AplikasiKalkulator','AplikasiKalender','AplikasiCatatan','AplikasiMediaLokal','Eksekusi perintah native belum tersedia']) assert.ok(component.includes(token),token);
console.log('Phase 590 working built-in desktop apps: PASS');

const productivity = readFileSync('src/desktop/apps/AplikasiKerja.tsx','utf8');
for (const token of ['localStorage','nusantara-workspace-','Simpan','Tambah baris','Ekspor CSV','Tambah slide','Berikutnya','onPointerDown','mailto:','Buka','Toko Aplikasi','Instalasi paket pihak ketiga']) assert.ok(productivity.includes(token),token);
for (const token of ['case \'editor\'','case \'lembar-kerja\'','case \'presentasi\'','case \'desain\'','case \'surel\'','case \'bantuan\'','case \'toko\'']) assert.ok(component.includes(token),token);
for (const token of ['.nd-work-editor','.nd-sheet','.nd-presentation','.nd-design','.nd-mail','.nd-help','.nd-store']) assert.ok(styles.includes(token),token);
console.log('Phase 590b productivity, creative, mail and help panels: PASS');

const hostBridge = readFileSync('native/desktop/linux/nusantara_webkit_host.c','utf8');
for (const token of ['window.nusantaraNative?.jaringan','jaringan.bacaStatus()','jaringan.atur(fitur, tujuan)','setNetworkBusy','networkMessage','Status aktual telah diperiksa ulang','berhasil diubah dan diverifikasi']) assert.ok(component.includes(token),token);
assert.ok(component.includes("disabled={networkBusy!==null || !window.nusantaraNative?.jaringan?.atur}"),'Kontrol radio nonaktif bila host native tidak tersedia');
assert.ok(!/setWifiEnabled\(v=>!v\)|setBluetoothEnabled\(v=>!v\)/.test(component),'Kontrol jaringan tidak boleh sekadar mengubah status lokal');
assert.ok(!/wifiEnabled, bluetoothEnabled/.test(component),'Status radio tidak disimpan sebagai preferensi palsu browser');
for (const token of ['konfirmasi_perubahan_radio','GTK_DIALOG_MODAL','GTK_RESPONSE_CANCEL','nmcli','bluetoothctl','jaringanStatus']) assert.ok(hostBridge.includes(token),token);
console.log('Phase 591 native quick network controls: PASS');
