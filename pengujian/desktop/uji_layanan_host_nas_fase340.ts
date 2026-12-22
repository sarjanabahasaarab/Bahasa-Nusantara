import { buatLayananHostNAS, type MesinPaketHostNAS, type OtorisasiHostNAS, type PratinjauHostNAS } from '../../src/paket/nas-host-service';
let lulus=0;
function pastikan(kondisi:unknown,pesan:string):asserts kondisi{if(!kondisi)throw new Error(pesan);lulus++;}
const pratinjau:PratinjauHostNAS={idAplikasi:'org.nusantara.contoh',nama:'Contoh',versi:'1.0.0',penerbit:'Nusantara',ditandatangani:true,penerbitTepercaya:true,targetKompatibel:true,ukuranByte:4096,izin:['berkas-baca','jaringan'],dapatDipasang:true,alasan:[]};
let pilihan:string|null='/host/dialog/contoh.nas';let token='token_pratinjau_0001';let waktu=1000;let pasangDipanggil=0;let hapusDipanggil=0;let adminDiizinkan=true;
const audit:Array<{tindakan:string;berhasil:boolean}>=[];
const mesin:MesinPaketHostNAS={
 async pilihPaketNAS(){return pilihan;},async periksaPaketNAS(){return {...pratinjau};},
 async pasangPaketNAS(jalur,izin){pasangDipanggil++;pastikan(jalur==='/host/dialog/contoh.nas','Jalur berasal dari pemilih native.');pastikan(izin.includes('berkas-baca'),'Izin diteruskan ke mesin.');return{sukses:true,idAplikasi:pratinjau.idAplikasi,nama:pratinjau.nama,versi:pratinjau.versi,pesan:'Terpasang.'};},
 async daftarAplikasiNAS(){return[{id:pratinjau.idAplikasi,nama:pratinjau.nama,versi:pratinjau.versi}];},
 async hapusPaketNAS(id){hapusDipanggil++;return{sukses:id===pratinjau.idAplikasi,pesan:'Dihapus.'};}
};
const otorisasi:OtorisasiHostNAS={
 async autorisasiAdministrator(){return adminDiizinkan;},async catatAudit(item){audit.push({tindakan:item.tindakan,berhasil:item.berhasil});},
 buatTokenAman(){return token;},sekarang(){return waktu;}
};
const layanan=buatLayananHostNAS({mesin,otorisasi,masaBerlakuPratinjauMs:100});
const hasilPratinjau=await layanan.pratinjauPemasangan() as Record<string,unknown>;
pastikan(hasilPratinjau.idPratinjau===token,'Pratinjau menghasilkan token host.');
const hasilPasang=await layanan.pasang({idPratinjau:token,izinDisetujui:['berkas-baca']}) as Record<string,unknown>;
pastikan(hasilPasang.berhasil===true&&Number(pasangDipanggil)===1,'Paket dipasang melalui mesin host.');
const ulang=await layanan.pasang({idPratinjau:token,izinDisetujui:[]}) as Record<string,unknown>;
pastikan(ulang.berhasil===false&&Number(pasangDipanggil)===1,'Token tidak dapat dipakai ulang.');
token='token_pratinjau_0002';mesin.periksaPaketNAS=async()=>({...pratinjau,penerbitTepercaya:false});
const ditolak=await layanan.pratinjauPemasangan() as Record<string,unknown>;
pastikan(typeof ditolak.pesan==='string'&&!ditolak.idPratinjau,'Penerbit tidak tepercaya ditolak.');
mesin.periksaPaketNAS=async()=>({...pratinjau});
token='token_pratinjau_0003';const kadaluarsa=await layanan.pratinjauPemasangan() as Record<string,unknown>;waktu+=101;
const hasilKedaluwarsa=await layanan.pasang({idPratinjau:String(kadaluarsa.idPratinjau),izinDisetujui:[]}) as Record<string,unknown>;
pastikan(hasilKedaluwarsa.berhasil===false&&Number(pasangDipanggil)===1,'Token kedaluwarsa ditolak.');
const salahIzin=await layanan.pasang({idPratinjau:'token_salah_0000000',izinDisetujui:['root']}) as Record<string,unknown>;
pastikan(salahIzin.berhasil===false,'Izin di luar allowlist ditolak.');
const salahKonfirmasi=await layanan.hapus({idAplikasi:pratinjau.idAplikasi,konfirmasiId:'lain'}) as Record<string,unknown>;
pastikan(salahKonfirmasi.berhasil===false&&Number(hapusDipanggil)===0,'Konfirmasi penghapusan wajib cocok.');
adminDiizinkan=false;const hapusTanpaAdmin=await layanan.hapus({idAplikasi:pratinjau.idAplikasi,konfirmasiId:pratinjau.idAplikasi}) as Record<string,unknown>;
pastikan(hapusTanpaAdmin.berhasil===false&&hapusDipanggil===0,'Penghapusan tanpa admin ditolak.');
adminDiizinkan=true;const hapusBerhasil=await layanan.hapus({idAplikasi:pratinjau.idAplikasi,konfirmasiId:pratinjau.idAplikasi}) as Record<string,unknown>;
pastikan(hapusBerhasil.berhasil===true&&Number(hapusDipanggil)===1,'Penghapusan memakai inventaris host.');
pilihan=null;const batal=await layanan.pratinjauPemasangan() as Record<string,unknown>;
pastikan(batal.pesan==='Pemilihan paket dibatalkan.','Pembatalan dialog tidak mengubah sistem.');
pastikan(audit.some(item=>item.tindakan==='pasang'&&item.berhasil),'Operasi pemasangan tercatat dalam audit.');

// Error native dapat mengandung jalur lokal atau data internal; renderer hanya menerima pesan aman.
const pesanRahasia='/home/pengguna/.rahasia/paket-internal.nas';
const mesinPemilihGagal={...mesin,async pilihPaketNAS(){throw new Error(pesanRahasia);}};
const layananPemilihGagal=buatLayananHostNAS({mesin:mesinPemilihGagal,otorisasi});
const gagalPilih=await layananPemilihGagal.pratinjauPemasangan() as Record<string,unknown>;
pastikan(gagalPilih.berhasil===false,'Kegagalan pemilih ditolak.');
pastikan(typeof gagalPilih.pesan==='string'&&!gagalPilih.pesan.includes(pesanRahasia),'Pesan exception pemilih tidak bocor.');

const mesinPemeriksaGagal={...mesin,async periksaPaketNAS(){throw new Error(pesanRahasia);}};
const layananPemeriksaGagal=buatLayananHostNAS({mesin:mesinPemeriksaGagal,otorisasi});
const gagalPeriksa=await layananPemeriksaGagal.pratinjauPemasangan() as Record<string,unknown>;
pastikan(gagalPeriksa.berhasil===false,'Kegagalan pemeriksa ditolak.');
pastikan(typeof gagalPeriksa.pesan==='string'&&!gagalPeriksa.pesan.includes(pesanRahasia),'Pesan exception pemeriksa tidak bocor.');


// Audit gagal setelah perubahan sistem tidak boleh mengubah hasil operasi yang sudah diketahui.
const auditAsli=otorisasi.catatAudit;
pilihan='/host/dialog/contoh.nas';
token='token_pratinjau_0004';
const pratinjauAudit=await layanan.pratinjauPemasangan() as Record<string,unknown>;
pastikan(typeof pratinjauAudit.idPratinjau==='string','Pratinjau harus berhasil sebelum kegagalan audit pemasangan disimulasikan.');
otorisasi.catatAudit=async(entri)=>{if(entri.tindakan==='pasang')throw new Error('disk penuh');await auditAsli(entri);};
const hasilAuditGagal=await layanan.pasang({idPratinjau:String(pratinjauAudit.idPratinjau),izinDisetujui:['berkas-baca']}) as Record<string,unknown>;
pastikan(hasilAuditGagal.berhasil===true&&String(hasilAuditGagal.pesan).includes('audit gagal'),'Kegagalan audit setelah pemasangan tidak menyamarkan hasil pemasangan yang sudah diketahui.');

const mesinHasilTakPasti={...mesin,async pasangPaketNAS(){throw new Error('koneksi terputus setelah commit');}};
token='token_pratinjau_0005';
const layananTakPasti=buatLayananHostNAS({mesin:mesinHasilTakPasti,otorisasi});
const pratinjauTakPasti=await layananTakPasti.pratinjauPemasangan() as Record<string,unknown>;
const hasilTakPasti=await layananTakPasti.pasang({idPratinjau:String(pratinjauTakPasti.idPratinjau),izinDisetujui:['berkas-baca']}) as Record<string,unknown>;
pastikan(hasilTakPasti.berhasil===false&&hasilTakPasti.hasilTidakDiketahui===true,'Exception saat operasi dimulai dilaporkan sebagai hasil tidak diketahui, bukan gagal pasti.');


// Jalur penghapusan juga harus mempertahankan hasil yang diketahui saat audit gagal.
const mesinHapusAudit={...mesin,async hapusPaketNAS(){return{sukses:true,pesan:'Dihapus.'};}};
const layananHapusAudit=buatLayananHostNAS({mesin:mesinHapusAudit,otorisasi});
otorisasi.catatAudit=async(entri)=>{if(entri.tindakan==='hapus')throw new Error('disk penuh');await auditAsli(entri);};
const hasilHapusAudit=await layananHapusAudit.hapus({idAplikasi:pratinjau.idAplikasi,konfirmasiId:pratinjau.idAplikasi}) as Record<string,unknown>;
pastikan(hasilHapusAudit.berhasil===true&&String(hasilHapusAudit.pesan).includes('audit gagal'),'Kegagalan audit setelah penghapusan tidak menyamarkan hasil yang sudah diketahui.');

const mesinHapusTakPasti={...mesin,async hapusPaketNAS(){throw new Error('koneksi terputus setelah commit');}};
const layananHapusTakPasti=buatLayananHostNAS({mesin:mesinHapusTakPasti,otorisasi});
otorisasi.catatAudit=auditAsli;
const hasilHapusTakPasti=await layananHapusTakPasti.hapus({idAplikasi:pratinjau.idAplikasi,konfirmasiId:pratinjau.idAplikasi}) as Record<string,unknown>;
pastikan(hasilHapusTakPasti.berhasil===false&&hasilHapusTakPasti.hasilTidakDiketahui===true,'Exception penghapusan setelah operasi dimulai dilaporkan sebagai hasil tidak diketahui.');

// Audit pratinjau gagal: tiket tidak boleh tersimpan atau mengunci token.
token='token_pratinjau_0006';
const layananAuditPratinjau=buatLayananHostNAS({mesin,otorisasi});
otorisasi.catatAudit=async(entri)=>{if(entri.tindakan==='pratinjau')throw new Error('disk penuh');await auditAsli(entri);};
const pratinjauGagalAudit=await layananAuditPratinjau.pratinjauPemasangan() as Record<string,unknown>;
pastikan(pratinjauGagalAudit.berhasil===false&&!pratinjauGagalAudit.idPratinjau,'Pratinjau gagal jika audit persisten gagal.');
otorisasi.catatAudit=auditAsli;
const pratinjauUlang=await layananAuditPratinjau.pratinjauPemasangan() as Record<string,unknown>;
pastikan(pratinjauUlang.idPratinjau===token,'Kegagalan audit tidak meninggalkan tiket pratinjau yatim atau mengunci token.');
// Batas tiket harus tetap berlaku ketika audit pratinjau berjalan bersamaan.
let lepaskanAudit!:()=>void;
let auditGateDimulai=false;
const auditGate=new Promise<void>(resolve=>{lepaskanAudit=resolve;});
const otorisasiGate:OtorisasiHostNAS={
  async autorisasiAdministrator(){return true;},
  async catatAudit(){auditGateDimulai=true;await auditGate;},
  buatTokenAman(){return 'token_pratinjau_0007';},
  sekarang(){return waktu;}
};
const layananBatas=buatLayananHostNAS({mesin,otorisasi:otorisasiGate,batasPratinjauAktif:1});
const pratinjauPertama=layananBatas.pratinjauPemasangan() as Promise<Record<string,unknown>>;
while(!auditGateDimulai) await Promise.resolve();
const pratinjauKedua=await layananBatas.pratinjauPemasangan() as Record<string,unknown>;
pastikan(!pratinjauKedua.idPratinjau,'Reservasi pratinjau menghormati batas aktif selama audit pertama tertunda.');
lepaskanAudit();
const hasilPertama=await pratinjauPertama;
pastikan(hasilPertama.idPratinjau==='token_pratinjau_0007','Pratinjau pertama diterbitkan setelah audit selesai.');

console.log('Fase 340: '+lulus+' pemeriksaan layanan host NAS lulus.');
