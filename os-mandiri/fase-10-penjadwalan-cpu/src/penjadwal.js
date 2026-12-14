const STATUS = new Set(['siap','berjalan','terblokir','selesai']);
const objek = x => x !== null && typeof x === 'object' && !Array.isArray(x);
const hasil = (errors=[],data={}) => ({valid:errors.length===0,errors,...data});
const PRIORITAS_MAKS=7;
export function validasiTugas(t) {
 if(!objek(t)) return hasil(['Data tugas harus berupa objek.']); const e=[];
 if(typeof t.nama!=='string'||!t.nama.trim()||t.nama.length>80)e.push('Nama tugas wajib 1–80 karakter.');
 if(!Number.isInteger(t.prioritas)||t.prioritas<0||t.prioritas>PRIORITAS_MAKS)e.push('Prioritas harus bilangan bulat 0–7.');
 if(t.tumpukanByte!==undefined&&(!Number.isSafeInteger(t.tumpukanByte)||t.tumpukanByte<4096||t.tumpukanByte%16!==0))e.push('Ukuran tumpukan harus minimal 4096 byte dan selaras 16 byte.');
 if(t.entriMemori!==undefined&&(!Number.isSafeInteger(t.entriMemori)||t.entriMemori<0))e.push('Entri memori harus bilangan bulat aman nonnegatif.');
 return hasil(e);
}
export function buatPenjadwal({kuantum=5,jumlahCpu=1,pencatatLog=null,integrasiSinkronisasi=null}={}) {
 if(!Number.isInteger(kuantum)||kuantum<1||kuantum>100000)throw new RangeError('Kuantum harus 1–100000 tick.');
 if(!Number.isInteger(jumlahCpu)||jumlahCpu<1||jumlahCpu>256)throw new RangeError('Jumlah CPU harus 1–256.');
 const tugas=new Map(), antrean=Array.from({length:PRIORITAS_MAKS+1},()=>[]), cpu=Array.from({length:jumlahCpu},()=>null);
 let idBerikut=1,urutan=0,waktu=0,pergantian=0,dijalankan=0,dibuat=0,diselesaikan=0;
 function log(tingkat,kodeEvent,pesan,prosesId) { if(pencatatLog) pencatatLog.catat({tingkat,komponen:'cpu',kodeEvent,pesan,...(prosesId===undefined?{}:{prosesId})}); }
 function masukAntrean(p) {p.status='siap';p.sisaKuantum=kuantum;p.urutan=++urutan;antrean[p.prioritas].push(p.id);}
 function lepasCpu(p) {const i=cpu.indexOf(p.id);if(i>=0)cpu[i]=null;}
 function pilih() { for(let pr=PRIORITAS_MAKS;pr>=0;pr--){while(antrean[pr].length){const id=antrean[pr].shift(),p=tugas.get(id);if(p&&p.status==='siap'&&p.prioritas===pr)return p;}}return null;}
 function dispatch(indeksCpu=0) {
  if(!Number.isInteger(indeksCpu)||indeksCpu<0||indeksCpu>=jumlahCpu)return hasil(['Indeks CPU tidak sah.']);
  if(cpu[indeksCpu]!==null)return hasil(['CPU masih menjalankan tugas; hentikan atau lepaskan tugas terlebih dahulu.']);
  const p=pilih();if(!p)return hasil([], {tugas:null,indeksCpu});p.status='berjalan';p.cpuId=indeksCpu;cpu[indeksCpu]=p.id;dijalankan++;log('INFO','PENJADWAL_DISPATCH',`Tugas ${p.nama} mulai berjalan.`,p.id);
  return hasil([], {tugas:salinPublik(p),indeksCpu});
 }
 function salinPublik(p){return {id:p.id,nama:p.nama,prioritas:p.prioritas,status:p.status,sisaKuantum:p.sisaKuantum,waktuBuat:p.waktuBuat,waktuJalan:p.waktuJalan,pergantianKonteks:p.pergantianKonteks,cpuId:p.cpuId??null,entriMemori:p.entriMemori??null,tumpukanByte:p.tumpukanByte};}
 function hentikan(indeksCpu,alasan='yield') {
  if(!Number.isInteger(indeksCpu)||indeksCpu<0||indeksCpu>=jumlahCpu)return hasil(['Indeks CPU tidak sah.']);
  const id=cpu[indeksCpu];if(id===null)return hasil(['CPU tidak sedang menjalankan tugas.']);const p=tugas.get(id);cpu[indeksCpu]=null;p.cpuId=null;p.pergantianKonteks++;pergantian++;
  if(alasan==='kuantum'||alasan==='yield'){masukAntrean(p);log('DEBUG','PENJADWAL_PREEMPT',`Tugas ${p.nama} kembali ke antrean siap.`,p.id);}
  else if(alasan==='blokir'){p.status='terblokir';p.sisaKuantum=kuantum;log('INFO','PENJADWAL_BLOKIR',`Tugas ${p.nama} terblokir.`,p.id);}
  else if(alasan==='selesai'){p.status='selesai';p.selesaiPada=waktu;diselesaikan++;log('INFO','PENJADWAL_SELESAI',`Tugas ${p.nama} selesai.`,p.id);}
  return hasil([], {tugas:salinPublik(p),alasan});
 }
 return {
  buat(input) {const v=validasiTugas(input);if(!v.valid)return v;const id=idBerikut++;const p={id,nama:input.nama.trim(),prioritas:input.prioritas,status:'siap',sisaKuantum:kuantum,waktuBuat:waktu,waktuJalan:0,pergantianKonteks:0,urutan:0,tumpukanByte:input.tumpukanByte??16384,...(input.entriMemori===undefined?{}:{entriMemori:input.entriMemori})};tugas.set(id,p);masukAntrean(p);dibuat++;log('INFO','PENJADWAL_TUGAS_DIBUAT',`Tugas ${p.nama} dibuat.`,id);return hasil([], {tugas:salinPublik(p)});},
  dispatch,
  tick(jumlah=1) {if(!Number.isInteger(jumlah)||jumlah<1||jumlah>100000)return hasil(['Jumlah tick harus 1–100000.']);const peristiwa=[];for(let n=0;n<jumlah;n++){waktu++;for(let i=0;i<jumlahCpu;i++){const id=cpu[i];if(id===null)continue;const p=tugas.get(id);p.waktuJalan++;p.sisaKuantum--;if(p.sisaKuantum<=0){const r=hentikan(i,'kuantum');peristiwa.push({indeksCpu:i,tugasId:id,jenis:'kuantum-habis'});}}}return hasil([], {waktu,peristiwa});},
  yield(indeksCpu=0){return hentikan(indeksCpu,'yield');},
  blokir(indeksCpu=0){return hentikan(indeksCpu,'blokir');},
  selesai(indeksCpu=0){return hentikan(indeksCpu,'selesai');},
  bangunkan(id){const p=tugas.get(id);if(!p)return hasil(['Tugas tidak ditemukan.']);if(p.status!=='terblokir')return hasil(['Hanya tugas terblokir yang dapat dibangunkan.']);masukAntrean(p);log('INFO','PENJADWAL_BANGUN',`Tugas ${p.nama} kembali siap.`,p.id);return hasil([], {tugas:salinPublik(p)});},
  ubahPrioritas(id,prioritas){const p=tugas.get(id);if(!p)return hasil(['Tugas tidak ditemukan.']);if(!Number.isInteger(prioritas)||prioritas<0||prioritas>PRIORITAS_MAKS)return hasil(['Prioritas harus bilangan bulat 0–7.']);const lama=p.prioritas;p.prioritas=prioritas;if(p.status==='siap'){masukAntrean(p);}log('INFO','PENJADWAL_PRIORITAS',`Prioritas tugas ${p.nama} berubah dari ${lama} menjadi ${prioritas}.`,id);return hasil([], {lama,baru:prioritas,tugas:salinPublik(p)});},
  ambil(id){const p=tugas.get(id);return p?hasil([], {tugas:salinPublik(p)}):hasil(['Tugas tidak ditemukan.']);},
  daftar(){return [...tugas.values()].map(salinPublik);},
  antreanSiap(){return [...tugas.values()].filter(p=>p.status==='siap').sort((a,b)=>b.prioritas-a.prioritas||a.urutan-b.urutan).map(p=>({id:p.id,prioritas:p.prioritas}));},
  cpu(){return cpu.map((id,indeksCpu)=>({indeksCpu,tugasId:id,status:id===null?'menganggur':'sibuk'}));},
  statistik(){const perStatus=Object.fromEntries([...STATUS].map(s=>[s,[...tugas.values()].filter(p=>p.status===s).length]));return {waktu,jumlahCpu,dibuat,diselesaikan,dijalankan,pergantianKonteks:pergantian,perStatus,siap:perStatus.siap,terblokir:perStatus.terblokir,berjalan:perStatus.berjalan};},
  verifikasi(){const errors=[];const aktifCpu=cpu.filter(x=>x!==null);if(new Set(aktifCpu).size!==aktifCpu.length)errors.push('Satu tugas berjalan pada lebih dari satu CPU.');for(const p of tugas.values()){const count=cpu.filter(x=>x===p.id).length;if(p.status==='berjalan'&&count!==1)errors.push(`Tugas ${p.id} tidak terikat tepat satu CPU.`);if(p.status!=='berjalan'&&count!==0)errors.push(`Tugas ${p.id} masih terikat CPU padahal tidak berjalan.`);if(p.status==='siap'&&!antrean.some(q=>q.includes(p.id)))errors.push(`Tugas siap ${p.id} tidak ada di antrean.`);}return hasil(errors,{jumlahTugas:tugas.size});},
  konfigurasi(){return {kuantum,jumlahCpu,prioritasMinimum:0,prioritasMaksimum:PRIORITAS_MAKS,algoritma:'prioritas-preemptif-dengan-round-robin-per-tingkat'};}
 };
}
