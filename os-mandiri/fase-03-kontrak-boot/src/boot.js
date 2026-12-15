const TAHAP = ['terima-kendali-bootloader','validasi-metadata','siapkan-konsol','petakan-memori','siapkan-lingkungan-kernel','serahkan-kendali'];
const ARSITEKTUR = new Set(['x86_64','aarch64']);
const WAJIB = ['versiKontrak','arsitektur','petaMemori','alamatKernel','ukuranKernel'];

export function validasiKontrak(data) {
  const masalah = [];
  if (!data || typeof data !== 'object' || Array.isArray(data)) return {valid:false,masalah:['Kontrak boot harus berupa objek.']};
  if (data.produk !== 'NUSANTARA OS' || data.fase !== 3) masalah.push('Identitas produk atau nomor fase tidak sesuai.');
  if (data.versiKontrak !== '0.1.0') masalah.push('Versi kontrak harus 0.1.0.');
  if (data.bahasa !== 'id-ID') masalah.push('Bahasa kontrak harus id-ID.');
  if (!Array.isArray(data.arsitektur) || data.arsitektur.length === 0 || data.arsitektur.some(x=>!ARSITEKTUR.has(x)) || new Set(data.arsitektur).size!==data.arsitektur.length) masalah.push('Daftar arsitektur tidak valid.');
  if (!Array.isArray(data.tahap) || data.tahap.length!==TAHAP.length || TAHAP.some((x,i)=>data.tahap[i]!==x)) masalah.push('Urutan enam tahap boot tidak sesuai.');
  if (!Array.isArray(data.metadataWajib) || WAJIB.some(x=>!data.metadataWajib.includes(x))) masalah.push('Daftar metadata wajib tidak lengkap.');
  const rentang=data.rentangMemori;
  if (!rentang || !Number.isSafeInteger(rentang.alamatMinimum) || !Number.isSafeInteger(rentang.alamatMaksimum) || rentang.alamatMinimum<0 || rentang.alamatMaksimum<=rentang.alamatMinimum || !Number.isSafeInteger(rentang.selarasByte) || rentang.selarasByte<1 || (rentang.selarasByte&(rentang.selarasByte-1))!==0) masalah.push('Batas atau penyelarasan memori tidak valid.');
  const aturan=data.aturanSerahKendali;
  if (!aturan || aturan.alamatKernelHarusSelaras!==4096 || aturan.interupsiDinonaktifkanSaatSerahKendali!==true || aturan.registerStackHarusValid!==true || aturan.registerBootInfoHarusDitetapkan!==true) masalah.push('Aturan serah-kendali belum lengkap atau tidak aman.');
  for (const arch of data.arsitektur ?? []) {
    const regs=data.registerMasuk?.[arch];
    if (!regs?.registerBootInfo || !regs?.registerStack) masalah.push(`Register masuk belum ditetapkan untuk ${arch}.`);
  }
  if (data.statusImplementasi!=='spesifikasi-dan-validator') masalah.push('Status implementasi harus menyatakan spesifikasi dan validator.');
  return {valid:masalah.length===0,masalah};
}

export function validasiInformasiBoot(info, kontrak) {
  const masalah=[];
  if (!info || typeof info!=='object' || Array.isArray(info)) return {valid:false,masalah:['Informasi boot harus berupa objek.']};
  for (const k of WAJIB) if (!(k in info)) masalah.push(`Metadata wajib hilang: ${k}.`);
  if (!kontrak.arsitektur.includes(info.arsitektur)) masalah.push('Arsitektur informasi boot tidak didukung kontrak.');
  if (!Number.isSafeInteger(info.alamatKernel) || !Number.isSafeInteger(info.ukuranKernel) || info.ukuranKernel<=0) masalah.push('Alamat atau ukuran kernel tidak valid.');
  else {
    const akhir=info.alamatKernel+info.ukuranKernel;
    if (info.alamatKernel%kontrak.aturanSerahKendali.alamatKernelHarusSelaras!==0) masalah.push('Alamat kernel tidak selaras 4096 byte.');
    if (!Number.isSafeInteger(akhir) || info.alamatKernel<kontrak.rentangMemori.alamatMinimum || akhir>kontrak.rentangMemori.alamatMaksimum) masalah.push('Rentang kernel berada di luar batas memori yang diizinkan.');
  }
  if (!Array.isArray(info.petaMemori) || info.petaMemori.length===0) masalah.push('Peta memori harus berisi sedikitnya satu entri.');
  else {
    const rentang=[...info.petaMemori].sort((a,b)=>a.awal-b.awal);
    for (let i=0;i<rentang.length;i++) {
      const e=rentang[i];
      if (!Number.isSafeInteger(e.awal)||!Number.isSafeInteger(e.ukuran)||e.awal<0||e.ukuran<=0) masalah.push(`Entri peta memori ke-${i} tidak valid.`);
      if (i>0 && Number.isSafeInteger(rentang[i-1].awal+rentang[i-1].ukuran) && e.awal<rentang[i-1].awal+rentang[i-1].ukuran) masalah.push('Peta memori memiliki rentang yang bertumpang tindih.');
    }
  }
  return {valid:masalah.length===0,masalah};
}

export function buatRingkasanBoot(kontrak) {
  const hasil=validasiKontrak(kontrak);
  return {produk:'NUSANTARA OS',fase:3,status:hasil.valid?'VALID':'TIDAK_VALID',arsitektur:hasil.valid?[...kontrak.arsitektur]:[],jumlahTahap:hasil.valid?kontrak.tahap.length:0,masalah:hasil.masalah};
}