const TINGKAT = new Set(['informasi', 'peringatan', 'kesalahan', 'fatal']);
const KATEGORI = new Set(['memori', 'interupsi', 'prosesor', 'perangkat', 'berkas', 'kernel', 'tidak-dikenal']);
const KODE = /^[A-Z][A-Z0-9_]{2,47}$/;
function hasil(errors = [], data = {}) { return { valid: errors.length === 0, errors, ...data }; }
export function validasiCatatanKesalahan(c) {
  const e=[]; if (!c || typeof c!=='object' || Array.isArray(c)) return hasil(['Catatan harus berupa objek.']);
  if (typeof c.kode!=='string' || !KODE.test(c.kode)) e.push('Kode kesalahan tidak sah.');
  if (!TINGKAT.has(c.tingkat)) e.push('Tingkat keparahan tidak dikenal.');
  if (!KATEGORI.has(c.kategori)) e.push('Kategori kesalahan tidak dikenal.');
  if (typeof c.pesan!=='string' || c.pesan.trim().length<3 || c.pesan.length>512) e.push('Pesan wajib berisi 3–512 karakter.');
  if (c.konteks!==undefined && (!c.konteks || typeof c.konteks!=='object' || Array.isArray(c.konteks))) e.push('Konteks harus berupa objek.');
  if (c.cpuId!==undefined && (!Number.isInteger(c.cpuId)||c.cpuId<0)) e.push('ID CPU harus bilangan bulat tidak negatif.');
  if (c.vektor!==undefined && (!Number.isInteger(c.vektor)||c.vektor<0||c.vektor>255)) e.push('Vektor harus 0–255.');
  return hasil(e);
}
export function buatCatatanKesalahan(input, waktu=new Date().toISOString()) {
  const v=validasiCatatanKesalahan(input); if(!v.valid) return hasil(v.errors);
  if(typeof waktu!=='string'||Number.isNaN(Date.parse(waktu))) return hasil(['Waktu catatan tidak valid.']);
  return hasil([], {catatan:Object.freeze({kode:input.kode,tingkat:input.tingkat,kategori:input.kategori,pesan:input.pesan.trim(),waktu,...(input.cpuId===undefined?{}:{cpuId:input.cpuId}),...(input.vektor===undefined?{}:{vektor:input.vektor}),...(input.konteks===undefined?{}:{konteks:Object.freeze({...input.konteks})})})});
}
export function buatPencatatKesalahan({kapasitas=256}={}) {
  if(!Number.isInteger(kapasitas)||kapasitas<1||kapasitas>100000) throw new RangeError('Kapasitas log harus 1–100000.');
  const data=[]; let terbuang=0;
  return {
    catat(input,waktu) { const r=buatCatatanKesalahan(input,waktu); if(!r.valid)return r; if(data.length===kapasitas){data.shift();terbuang++;} data.push(r.catatan); return hasil([],{catatan:r.catatan}); },
    semua(){return data.map(x=>({...x,konteks:x.konteks?{...x.konteks}:undefined}));},
    cari(f={}){return data.filter(x=>(f.tingkat===undefined||x.tingkat===f.tingkat)&&(f.kategori===undefined||x.kategori===f.kategori)&&(f.kode===undefined||x.kode===f.kode)).map(x=>({...x}));},
    statistik(){return {jumlah:data.length,kapasitas,terbuang,perTingkat:Object.fromEntries([...TINGKAT].map(k=>[k,data.filter(x=>x.tingkat===k).length]))};},
    bersihkan(){const jumlah=data.length;data.length=0;return {dibersihkan:jumlah};}
  };
}
export function tentukanTindakan(t) {
  if(!TINGKAT.has(t))return hasil(['Tingkat keparahan tidak dikenal.']);
  const tindakan={informasi:'catat-dan-lanjutkan',peringatan:'catat-dan-lanjutkan',kesalahan:'catat-dan-laporkan',fatal:'hentikan-kernel-dan-panic'}[t];
  return hasil([],{tingkat:t,tindakan,bolehLanjut:t!=='fatal'});
}
export function buatPengelolaPanic({aktif=true}={}) {
  let status='normal', laporan=null;
  return {
    picu(input,waktu){if(!aktif)return hasil(['Mekanisme panic dinonaktifkan.']);if(status==='panic')return hasil(['Panic sudah dipicu; pemicuan ulang ditolak.'],{status});const r=buatCatatanKesalahan({...input,tingkat:'fatal'},waktu);if(!r.valid)return hasil(r.errors);status='panic';laporan=Object.freeze({status,kode:r.catatan.kode,kategori:r.catatan.kategori,pesan:r.catatan.pesan,waktu:r.catatan.waktu,tindakan:'hentikan-kernel',pesanTampilan:'Terjadi kesalahan fatal. Kernel dihentikan untuk melindungi sistem.'});return hasil([],{status,laporan:{...laporan}});},
    status(){return {status,panicAktif:status==='panic'};},
    laporan(){return laporan?{...laporan}:null;}
  };
}
export function buatPenanganKesalahan({pencatat=buatPencatatKesalahan(),panic=buatPengelolaPanic()}={}) {
  return {tangani(input,waktu){const r=buatCatatanKesalahan(input,waktu);if(!r.valid)return hasil(r.errors);const s=pencatat.catat(input,waktu);if(!s.valid)return s;const t=tentukanTindakan(input.tingkat);if(!t.valid)return t;if(input.tingkat==='fatal'){const p=panic.picu(input,waktu);if(!p.valid)return p;return hasil([],{catatan:r.catatan,tindakan:t.tindakan,bolehLanjut:false,panic:p.laporan});}return hasil([],{catatan:r.catatan,tindakan:t.tindakan,bolehLanjut:true});}};
}
