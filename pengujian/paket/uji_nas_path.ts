import { jalurRelatifAman, kunciJalurPortabel } from '../../src/paket/nas-path';
function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
}
for (const jalur of ['utama.nusantara','assets/logo.svg','data/arsip-2026/catatan.txt','folder/nama berkas.txt','folder/berkas-é.txt']) {
  pastikan(jalurRelatifAman(jalur), \`Jalur aman harus diterima: \${jalur}\`);
}
for (const jalur of ['', '.', '..', '../rahasia', 'folder/../../rahasia', '/etc/passwd',
  'C:/Windows/win.ini', 'folder\\rahasia.txt', 'folder//kosong', 'folder/./file.txt',
  'folder/../file.txt', 'CON', 'con.txt', 'PRN.log', 'AUX', 'NUL.txt', 'COM1.bin',
  'LPT9.dat', 'nama.', 'nama ', 'a:b', 'a?b', 'a*b', 'a<b', 'a>b', 'a|b',
  'kontrol\u0001.txt', 'del\u007f.txt']) {
  pastikan(!jalurRelatifAman(jalur), \`Jalur berbahaya harus ditolak: \${JSON.stringify(jalur)}\`);
}
pastikan(kunciJalurPortabel('Folder/Readme.TXT') === kunciJalurPortabel('folder/readme.txt'),
  'Kunci jalur harus mengabaikan perbedaan kapitalisasi.');
pastikan(kunciJalurPortabel('café.txt') === kunciJalurPortabel('cafe\u0301.txt'),
  'Kunci jalur harus menyatukan bentuk Unicode NFC/NFD.');
pastikan(kunciJalurPortabel('folder/a.txt') !== kunciJalurPortabel('folder2/a.txt'),
  'Kunci jalur tidak boleh menggabungkan direktori yang berbeda.');
console.log('[NAS Path] Seluruh pemeriksaan kebijakan jalur portabel lulus.');
