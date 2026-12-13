/** Fase 367 — diagnosis read-only pemulihan arsip audit NAS. */
export type StatusDiagnosisArsipNAS = 'siap_dipulihkan' | 'kunci_tidak_tersedia' | 'integritas_gagal' | 'tidak_dapat_diperiksa';
export interface HasilDiagnosisArsipNAS {
  nama: string;
  status: StatusDiagnosisArsipNAS;
  terenkripsi: boolean;
  idKunci?: string;
  alasan: string;
}
export interface ItemArsipDiagnosisNAS { nama: string; }
export interface DependensiDiagnosisArsipNAS {
  baca(nama: string): Promise<string>;
  periksaKunci(id: string): Promise<boolean>;
  verifikasi(isiTersimpan: string, terenkripsi: boolean): Promise<void>;
}

/** Tidak menulis, menghapus, memulihkan jurnal, atau mengaktifkan kunci. */
export async function diagnosisPemulihanArsipNAS(
  daftar: ItemArsipDiagnosisNAS[],
  dependensi: DependensiDiagnosisArsipNAS,
): Promise<HasilDiagnosisArsipNAS[]> {
  if (!Array.isArray(daftar) || daftar.length > 200) {
    throw new Error('Jumlah arsip melebihi batas diagnosis aman (200).');
  }
  const hasil: HasilDiagnosisArsipNAS[] = [];
  for (const item of daftar) {
    if (!item || typeof item.nama !== 'string' || !/^audit-[a-f0-9]{24}\\.nas-archive\\.json$/.test(item.nama)) {
      throw new Error('Nama arsip tidak valid untuk diagnosis.');
    }
    let tersimpan: string;
    try { tersimpan = await dependensi.baca(item.nama); }
    catch {
      hasil.push({ nama: item.nama, status: 'tidak_dapat_diperiksa', terenkripsi: false, alasan: 'Berkas arsip tidak dapat dibaca oleh host.' });
      continue;
    }
    let terenkripsi = false;
    let idKunci: string | undefined;
    try {
      const parsed = JSON.parse(tersimpan) as Record<string, unknown>;
      terenkripsi = parsed?.format === 'nusantara-nas-audit-encrypted';
      if (terenkripsi) {
        if (typeof parsed.idKunci !== 'string' || !/^[a-zA-Z0-9._-]{1,80}$/.test(parsed.idKunci)) {
          hasil.push({ nama: item.nama, status: 'integritas_gagal', terenkripsi, alasan: 'Identitas kunci pada amplop arsip tidak valid.' });
          continue;
        }
        idKunci = parsed.idKunci;
        let tersedia = false;
        try { tersedia = await dependensi.periksaKunci(idKunci); } catch { tersedia = false; }
        if (!tersedia) {
          hasil.push({ nama: item.nama, status: 'kunci_tidak_tersedia', terenkripsi, idKunci, alasan: 'Kunci arsip tidak ditemukan atau penyimpanan rahasia OS tidak dapat diakses.' });
          continue;
        }
      }
      await dependensi.verifikasi(tersimpan, terenkripsi);
      hasil.push({ nama: item.nama, status: 'siap_dipulihkan', terenkripsi, ...(idKunci ? { idKunci } : {}), alasan: 'Arsip dapat dibaca, kunci tersedia bila diperlukan, dan integritas arsip lolos verifikasi.' });
    } catch {
      hasil.push({ nama: item.nama, status: 'integritas_gagal', terenkripsi, ...(idKunci ? { idKunci } : {}), alasan: 'Dekripsi, format, atau rantai integritas arsip gagal diverifikasi.' });
    }
  }
  return hasil;
}
