/** Validasi inventaris perangkat keras dari host native. */
export interface PerangkatKeras {
  id: string;
  nama: string;
  kategori: string;
  status?: string;
  produsen?: string;
  model?: string;
  driver?: string;
}
const teks=(v:unknown,max=180):string|undefined=>typeof v==='string'&&v.trim().length>0&&v.length<=max?v.trim():undefined;
export function normalisasiInventarisPerangkat(data:unknown):PerangkatKeras[]|undefined {
  if(!data||typeof data!=='object'||Array.isArray(data)) return undefined;
  const daftar=(data as Record<string,unknown>).perangkat;
  if(!Array.isArray(daftar)||daftar.length>200) return undefined;
  const hasil:PerangkatKeras[]=[];
  for(const nilai of daftar){
    if(!nilai||typeof nilai!=='object'||Array.isArray(nilai)) continue;
    const d=nilai as Record<string,unknown>;
    const id=teks(d.id,128),nama=teks(d.nama),kategori=teks(d.kategori,80);
    if(!id||!nama||!kategori) continue;
    hasil.push({id,nama,kategori,status:teks(d.status,80),produsen:teks(d.produsen),model:teks(d.model),driver:teks(d.driver)});
  }
  return hasil;
}
