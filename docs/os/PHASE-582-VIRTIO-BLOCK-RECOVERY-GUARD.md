# Phase 582 — VirtIO Block DMA recovery guard

## Tujuan
Mencegah buffer DMA request dilepas hanya karena operasi VirtIO Block mengalami timeout. Timeout bukan pembatalan dan perangkat mungkin masih mengakses memori.

## Aturan
- Inisialisasi dengan jumlah request yang masih berpotensi diakses perangkat.
- Request hanya boleh dihitung selesai setelah completion divalidasi dan direclaim melalui dispatcher normal.
- Buffer dapat dilepas jika seluruh request telah selesai, atau setelah jalur pemulihan membuktikan DMA benar-benar quiesced.
- Bukti quiescence mensyaratkan perangkat berhenti, PCI Bus Master dinonaktifkan, reset selesai/terbaca, dan pengiriman interrupt tersinkronisasi.
- Fungsi ini hanya memvalidasi pernyataan dari lapisan platform; ia tidak mematikan Bus Master, melakukan reset, atau mengosongkan descriptor pool.

## Batasan
Setelah reset, descriptor pool dan software queue tetap memerlukan prosedur reset/reinisialisasi tersendiri. Status `may_release_dma` hanya mengatur lifetime buffer request, bukan izin untuk menggunakan kembali descriptor atau queue.

## Pengujian
Workflow mengompilasi C11 dengan `-Wall -Wextra -Werror -pedantic` dan menguji timeout, penyelesaian parsial, bukti recovery yang tidak lengkap, quiescence penuh, dan transisi tidak valid. Ini bukan bukti reset PCI atau DMA perangkat nyata.
