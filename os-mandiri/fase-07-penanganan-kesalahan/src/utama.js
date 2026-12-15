import fs from 'node:fs';
import {buatPencatatKesalahan,buatPengelolaPanic,buatPenanganKesalahan} from './kesalahan.js';
const konfigurasi=JSON.parse(fs.readFileSync(new URL('../konfigurasi/kesalahan.json',import.meta.url),'utf8'));
const pencatat=buatPencatatKesalahan({kapasitas:konfigurasi.kebijakan.kapasitasLog});
const panic=buatPengelolaPanic({aktif:konfigurasi.kebijakan.panicUntukKesalahanFatal});
const penangan=buatPenanganKesalahan({pencatat,panic});
const contoh=[
 {kode:'MEMORI_PERINGATAN',tingkat:'peringatan',kategori:'memori',pesan:'Cadangan halaman memori mulai menipis.'},
 {kode:'CPU_PENGECUALIAN',tingkat:'kesalahan',kategori:'prosesor',pesan:'Pengecualian CPU diterima dari pengendali interupsi.',vektor:14,cpuId:0},
 {kode:'KERNEL_FATAL',tingkat:'fatal',kategori:'kernel',pesan:'Kondisi kernel tidak dapat dipulihkan.'}
];
const hasilContoh=contoh.map((x,i)=>penangan.tangani(x,new Date(Date.UTC(2026,0,1,0,0,i)).toISOString()));
const berhasil=hasilContoh.every(x=>x.valid)&&panic.status().panicAktif;
console.log(JSON.stringify({produk:konfigurasi.produk,fase:konfigurasi.fase,status:berhasil?'VALID':'TIDAK_VALID',hasilPenanganan:hasilContoh,statistikLog:pencatat.statistik(),statusPanic:panic.status(),batas:'kontrak dan simulasi ruang pengguna; belum menghentikan CPU atau menulis log ke perangkat kernel'},null,2));
if(!berhasil)process.exitCode=1;
