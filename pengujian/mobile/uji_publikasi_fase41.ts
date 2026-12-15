/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Phase 41
 * Suite Pengujian Komprehensif Mobile App Store Integration & Automated Release
 */

import * as crypto from 'crypto';
import * as fs from 'fs';
import * as http from 'http';
import * as os from 'os';
import * as path from 'path';
import {
  PublishingManager,
  GooglePlayClient,
  PlayTrackManager,
  PlayValidation,
  PlayReleaseManager,
  AppStoreConnectClient,
  TestFlightManager,
  IOSValidation,
  AppStoreReleaseManager,
  AppMetadataManager,
  StoreListingManager,
  LocalizationManager,
  ScreenshotManager,
  ReleaseNotesManager,
  SecretProvider,
  CredentialValidator,
  CredentialManager,
  ApprovalGate,
  ReleasePipeline,
  RollbackPlanner,
  ComplianceValidator,
  ReleaseReadiness,
  StoreValidator,
  PublishingHistoryManager,
  PublishingReportGenerator,
  StoreRegistry,
} from '../../src/mobile/publishing';
import { MobileCLI } from '../../src/mobile/cli/mobile_cli';
import { NusantaraCLI } from '../../src/paket/cli';
import { Interpreter } from '../../src/interpreter/interpreter';
import { PenulisOutputBuffer } from '../../src/interpreter/outputWriter';
import { Parser } from '../../src/parser/parser';
import { Lexer } from '../../src/lexer/lexer';

let totalUji = 0;
let ujiLulus = 0;

function pastikan(kondisi: boolean, pesan: string): void {
  totalUji++;
  if (!kondisi) {
    console.error(`  [✗ GAGAL] ${pesan}`);
    throw new Error(`Uji gagal: ${pesan}`);
  }
  ujiLulus++;
  console.log(`  [✓ LULUS] ${pesan}`);
}

function crc32Zip(data: Buffer): number {
  let crc = 0xffffffff;
  for (const byte of data) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit++) crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function buatZipAABFixture(entries: Array<[string, string]>): Buffer {
  const localParts: Buffer[] = [];
  const centralParts: Buffer[] = [];
  let offset = 0;
  for (const [name, text] of entries) {
    const nameBytes = Buffer.from(name, 'utf8');
    const body = Buffer.from(text, 'utf8');
    const crc = crc32Zip(body);
    const local = Buffer.alloc(30);
    local.writeUInt32LE(0x04034b50, 0);
    local.writeUInt16LE(20, 4);
    local.writeUInt16LE(0, 6);
    local.writeUInt16LE(0, 8);
    local.writeUInt32LE(crc, 14);
    local.writeUInt32LE(body.length, 18);
    local.writeUInt32LE(body.length, 22);
    local.writeUInt16LE(nameBytes.length, 26);
    local.writeUInt16LE(0, 28);
    localParts.push(local, nameBytes, body);

    const central = Buffer.alloc(46);
    central.writeUInt32LE(0x02014b50, 0);
    central.writeUInt16LE(20, 4);
    central.writeUInt16LE(20, 6);
    central.writeUInt16LE(0, 8);
    central.writeUInt16LE(0, 10);
    central.writeUInt32LE(crc, 16);
    central.writeUInt32LE(body.length, 20);
    central.writeUInt32LE(body.length, 24);
    central.writeUInt16LE(nameBytes.length, 28);
    central.writeUInt16LE(0, 30);
    central.writeUInt16LE(0, 32);
    central.writeUInt16LE(0, 34);
    central.writeUInt32LE(0, 38);
    central.writeUInt32LE(offset, 42);
    centralParts.push(central, nameBytes);
    offset += local.length + nameBytes.length + body.length;
  }
  const centralDirectory = Buffer.concat(centralParts);
  const eocd = Buffer.alloc(22);
  eocd.writeUInt32LE(0x06054b50, 0);
  eocd.writeUInt16LE(0, 4);
  eocd.writeUInt16LE(0, 6);
  eocd.writeUInt16LE(entries.length, 8);
  eocd.writeUInt16LE(entries.length, 10);
  eocd.writeUInt32LE(centralDirectory.length, 12);
  eocd.writeUInt32LE(offset, 16);
  eocd.writeUInt16LE(0, 20);
  return Buffer.concat([...localParts, centralDirectory, eocd]);
}

async function jalankanSemuaPengujianFase41() {
  console.log('======================================================================');
  console.log('PENGUJIAN FASE 41 — MOBILE APP STORE INTEGRATION & AUTOMATED RELEASE');
  console.log('Target Versi: v0.41.0');
  console.log('======================================================================\n');

  // -------------------------------------------------------------------------
  // [1] Keamanan Kredensial & Penyamaran Rahasia (Anti-Leak)
  // -------------------------------------------------------------------------
  console.log('[1] Keamanan Kredensial & Anti-Leak (SecretProvider & Validator)');
  {
    const maskedString = SecretProvider.samarkan('super-secret-key-12345');
    pastikan(maskedString.startsWith('su') && maskedString.endsWith('45'), 'String rahasia harus disamarkan tengahnya');
    pastikan(!maskedString.includes('secret'), 'Kata kunci rahasia tidak boleh muncul dalam string tersamar');

    const emailMasked = SecretProvider.samarkanEmail('play-deployer@my-cloud-project.iam.gserviceaccount.com');
    pastikan(emailMasked.includes('pl***r@my-cloud-project.iam.gserviceaccount.com'), 'Email service account harus disamarkan');

    const rawPem = '-----BEGIN PRIVATE KEY-----\nMIIEvgIBADANBgkqhkiG9w0BAQEFAASC...\n-----END PRIVATE KEY-----';
    const pemMasked = SecretProvider.samarkan(rawPem);
    pastikan(pemMasked.includes('[KUNCI PRIVAT DISEMIRINGKAN / DIRAHASIAKAN]'), 'Kunci PEM harus disensor total');

    const logWithBearer = 'Sending request to API with Authorization: Bearer eyJhbGciOiJFUzI1NiIsImtp...';
    const logClean = SecretProvider.bersihkanLogDariRahasia(logWithBearer);
    pastikan(logClean.includes('Bearer [TOKEN_DIRAHASIAKAN]'), 'Bearer token harus disaring dari log');

    // Validasi Service Account Google
    const validSa = CredentialValidator.validasiServiceAccountGoogle({
      type: 'service_account',
      project_id: 'nusantara-mobile-prod',
      client_email: 'deployer@nusantara-mobile-prod.iam.gserviceaccount.com',
      private_key: '-----BEGIN PRIVATE KEY-----\nABC123\n-----END PRIVATE KEY-----',
    });
    pastikan(validSa.valid, 'Service account valid harus dinyatakan valid');

    const invalidSa = CredentialValidator.validasiServiceAccountGoogle({
      type: 'user_account',
      client_email: 'bukan-email-sah',
    });
    pastikan(!invalidSa.valid && invalidSa.daftarGalat.length >= 2, 'Service account tidak sah harus ditolak');

    // Validasi Kredensial App Store Connect
    const validAsc = CredentialValidator.validasiAppStoreConnect(
      '57246542-96fe-1a63-e053-0824d011072a',
      '2X9R4HXF34',
      '-----BEGIN PRIVATE KEY-----\nEC_KEY\n-----END PRIVATE KEY-----'
    );
    pastikan(validAsc.valid, 'Kredensial App Store Connect lengkap harus valid');

    const invalidAsc = CredentialValidator.validasiAppStoreConnect('', 'KEY', '');
    pastikan(!invalidAsc.valid, 'Kredensial ASC kosong harus ditolak');

    // Anti-Hardcoded Secret Scanner
    const kodeBermasalah = 'const key = "-----BEGIN RSA PRIVATE KEY-----\\nSECRET";';
    const scanResult = CredentialValidator.periksaBebasHardcode(kodeBermasalah);
    pastikan(!scanResult.aman && scanResult.temuan.length > 0, 'Pemindai harus mendeteksi kunci privat yang di-hardcode');
  }

  // -------------------------------------------------------------------------
  // [2] Google Play Developer API & Track Management
  // -------------------------------------------------------------------------
  console.log('\n[2] Google Play Developer API & Track Management');
  {
    const client = new GooglePlayClient({
      applicationId: 'id.nusantara.aplikasi',
      packageName: 'id.nusantara.aplikasi',
      defaultTrack: 'internal',
      autoCommitEdit: false,
    });

    const statusKoneksi = await client.ujiKoneksi();
    pastikan(statusKoneksi.packageName === 'id.nusantara.aplikasi', 'Package name harus sesuai');
    pastikan(statusKoneksi.modeSandbox, 'Tanpa env resmi, client harus berjalan di Sandbox aman');

    const editRes = await client.buatEdit(true);
    pastikan(editRes.sukses && editRes.editId !== undefined, 'Pembuatan Edit API harus berhasil');

    const uploadRes = await client.unggahAAB(
      'dist/mobile/android/release/app.aab',
      1,
      'abc123sha256',
      1024 * 1024,
      'internal',
      true
    );
    pastikan(uploadRes.sukses && uploadRes.versionCode === 1, 'Upload AAB ke edit harus berhasil');

    // Validasi Kelayakan Play Store
    const valPlay = PlayValidation.validasiKelayakan({
      packageName: 'id.nusantara.aplikasi',
      versionCode: 2,
      targetSdk: 34,
      track: 'internal',
      versiLamaMaxCode: 1,
      namaBerkasAAB: 'app.aab',
    });
    pastikan(valPlay.valid, 'Validasi rilis Play Store sah harus lulus');

    const valPlayTargetSdkRendah = PlayValidation.validasiKelayakan({
      packageName: 'id.nusantara.aplikasi',
      versionCode: 3,
      targetSdk: 31, // Di bawah kebijakan minimal 34
      track: 'internal',
    });
    pastikan(!valPlayTargetSdkRendah.valid, 'Target SDK di bawah 34 harus ditolak untuk rilis Google Play baru');

    const valPlayVersionCodeTurun = PlayValidation.validasiKelayakan({
      packageName: 'id.nusantara.aplikasi',
      versionCode: 1,
      targetSdk: 34,
      track: 'internal',
      versiLamaMaxCode: 2,
    });
    pastikan(!valPlayVersionCodeTurun.valid, 'Version code tidak boleh turun atau sama dengan rilis sebelumnya');

    // Track Manager
    const trackMgr = new PlayTrackManager(client);
    const tracks = await trackMgr.dapatkanSemuaTrack();
    pastikan(tracks.length === 4, 'Harus ada 4 track resmi (internal, closed, open, production)');

    const resTrack = await trackMgr.tetapkanRilisTrack({
      track: 'internal',
      versionCode: 2,
      userFraction: 1.0,
    });
    pastikan(resTrack.sukses && resTrack.rilis.versionCodes.includes(2), 'Track internal harus memuat version code baru');

    const resPromo = await trackMgr.promosikanBuild('internal', 'closed', 2);
    pastikan(resPromo.sukses, 'Promosi build dari internal ke closed testing harus berhasil');
  }

  // -------------------------------------------------------------------------
  // [3] App Store Connect API & TestFlight Management
  // -------------------------------------------------------------------------
  console.log('\n[3] App Store Connect API & TestFlight Management');
  {
    const client = new AppStoreConnectClient({
      bundleId: 'id.nusantara.aplikasi',
      defaultChannel: 'testflight',
    });

    const statusAsc = await client.ujiKoneksi();
    pastikan(statusAsc.bundleId === 'id.nusantara.aplikasi', 'Bundle ID harus cocok');
    pastikan(statusAsc.modeSandbox, 'Tanpa kunci fisik, koneksi harus berjalan dalam mode sandbox aman');

    // Kredensial sementara hanya untuk menguji pembentukan klaim JWT secara lokal.
    // Jangan memakai kredensial contoh sebagai akses ke layanan Apple sungguhan.
    const ascTestKeyPair = crypto.generateKeyPairSync('ec', { namedCurve: 'prime256v1' });
    const ascTestPrivateKey = ascTestKeyPair.privateKey.export({ type: 'pkcs8', format: 'pem' }) as string;
    const jwtTestClient = new AppStoreConnectClient({
      bundleId: 'id.nusantara.aplikasi',
      defaultChannel: 'testflight',
      issuerId: '00000000-0000-4000-8000-000000000041',
      keyId: 'NUSANTARA1',
      kunciPrivatPem: ascTestPrivateKey,
    });
    const jwtData = jwtTestClient.buatTokenJWTHeaderPayload();
    pastikan(jwtData.header.alg === 'ES256', 'Header JWT Apple harus menggunakan algoritma ES256');
    pastikan(jwtData.payload.aud === 'appstoreconnect-v1', 'Audience JWT harus appstoreconnect-v1');

    const uploadAsc = await client.unggahBuild(
      'dist/mobile/ios/archive/app.xcarchive',
      '1.0.0',
      1,
      2048 * 1024,
      'sha256ios',
      true
    );
    pastikan(uploadAsc.sukses, 'Upload build iOS ke App Store Connect harus sukses');

    // TestFlight Manager
    const tfMgr = new TestFlightManager(client);
    const resBeta = await tfMgr.siapkanRilisBeta({
      buildVersion: '1.0.0',
      buildNumber: 1,
      catatanBeta: { id: 'Mohon uji fitur autentikasi dan sinkronisasi data.' },
      aktifkanEksternal: true,
    });
    pastikan(resBeta.sukses, 'Persiapan rilis beta TestFlight harus sukses');
    pastikan(resBeta.infoBeta.statusProcessing === 'processing', 'Build TestFlight harus tetap processing sampai status dikonfirmasi oleh API Apple');
    pastikan(!resBeta.infoBeta.eksternalTersedia, 'Penguji eksternal tidak boleh diaktifkan sebelum status dan kepatuhan build dikonfirmasi Apple');
    pastikan(resBeta.infoBeta.grupPenguji.length >= 2, 'Grup penguji internal harus terdaftar');
    pastikan(Boolean(resBeta.infoBeta.tanggalKedaluwarsa), 'Tanggal kedaluwarsa 90 hari harus terhitung');

    // Validasi iOS
    const valIos = IOSValidation.validasiKelayakan({
      bundleId: 'id.nusantara.aplikasi',
      version: '1.0.0',
      buildNumber: 1,
      deploymentTarget: '15.0',
      hasExportComplianceDeclaration: true,
    });
    pastikan(valIos.valid, 'Validasi rilis iOS sah harus lulus');

    const valIosInvalid = IOSValidation.validasiKelayakan({
      bundleId: 'invalid_bundle_name',
      version: '1.0.0',
      buildNumber: 0,
    });
    pastikan(!valIosInvalid.valid, 'Bundle ID salah atau build number 0 harus ditolak');
  }

  // -------------------------------------------------------------------------
  // [4] Metadata Toko, Lokalisasi & Aset Grafis
  // -------------------------------------------------------------------------
  console.log('\n[4] Metadata Toko, Lokalisasi & Aset Grafis');
  {
    const defaultMeta = AppMetadataManager.buatDefaultMetadata();
    const valMeta = AppMetadataManager.validasiMetadata(defaultMeta);
    pastikan(valMeta.valid, 'Default metadata harus valid 100%');
    pastikan(valMeta.skorKelengkapan === 100, 'Skor kelengkapan metadata harus 100%');

    // Uji Batas Karakter Google Play (Nama maks 30, Deskripsi Singkat maks 80)
    const metaJudulPanjang = AppMetadataManager.buatDefaultMetadata();
    metaJudulPanjang.listingPerLocale.id.namaAplikasi = 'Nama Aplikasi Ini Sangat Panjang Melebihi Tiga Puluh Karakter Resmi';
    const valJudulPanjang = AppMetadataManager.validasiMetadata(metaJudulPanjang);
    pastikan(!valJudulPanjang.valid, 'Nama aplikasi melebihi 30 karakter harus ditolak');

    // Uji Lokalisasi
    const daftarBahasa = LocalizationManager.dapatkanDaftarBahasa();
    pastikan(daftarBahasa.length >= 7, 'Harus mendukung minimal 7 bahasa (id, en, ms, ar, ja, zh, es)');

    const kelengkapan = LocalizationManager.validasiKelengkapan(defaultMeta.listingPerLocale, ['id', 'en']);
    pastikan(kelengkapan.bahasaHilang.includes('en'), 'Harus mendeteksi bahasa wajib yang belum diterjemahkan');

    // Fallback translation
    const fallbackEn = LocalizationManager.buatListingFallback(defaultMeta.listingPerLocale.id, 'en');
    pastikan(fallbackEn.locale === 'en', 'Fallback locale harus en');

    // Uji Aset Screenshot & Ikon
    const mockAset = ScreenshotManager.buatMockDaftarAset();
    const valAset = ScreenshotManager.validasiSemuaAset(mockAset);
    pastikan(valAset.valid, 'Kumpulan mock aset standar harus valid');
    pastikan(valAset.asetValid === mockAset.length, 'Seluruh aset mock harus terverifikasi');

    // Aset ukuran salah
    const asetIkonSalah: any = {
      tipe: 'ikon_aplikasi',
      platform: 'android',
      locale: 'id',
      jalurBerkas: 'aset/ikon/ikon-salah.png',
      lebar: 300, // Harus 512
      tinggi: 300,
      ukuranKb: 100,
      format: 'png',
    };
    const valAsetSalah = ScreenshotManager.validasiBerkasAset(asetIkonSalah);
    pastikan(!valAsetSalah.valid, 'Ikon non-512x512 harus ditolak');

    // Release Notes Generator
    const notesChangelog = ReleaseNotesManager.buatDraftCatatanRilis(
      '1.0.0',
      1,
      'changelog',
      '## [1.0.0] - 2026-11-02\n- Fitur baru: Kompilasi AAB otomatis\n- Peningkatan: Kecepatan startup aplikasi\n- Perbaikan: Masalah memori pada cache'
    );
    pastikan(notesChangelog.valid, 'Catatan rilis dari changelog harus valid');
    pastikan(notesChangelog.karakterPerLocale['id'] <= 500, 'Catatan rilis tidak boleh melebihi 500 karakter');

    const notesGit = ReleaseNotesManager.buatDraftCatatanRilis(
      '1.0.0',
      1,
      'git',
      'feat: integrasi Google Play API\nfix: perbaiki token kedaluwarsa\nchore: internal refactor'
    );
    pastikan(notesGit.kontenPerLocale['id'].includes('Fitur baru'), 'Pesan commit konvensional harus diformat rapi');
    pastikan(!notesGit.kontenPerLocale['id'].includes('chore: internal refactor'), 'Commit internal harus disaring');
  }

  // -------------------------------------------------------------------------
  // [5] Release Pipeline Otomatis (11 Tahap) & Gerbang Persetujuan (Approval Gate)
  // -------------------------------------------------------------------------
  console.log('\n[5] Release Pipeline Otomatis & Approval Gate');
  {
    const approvalGate = ApprovalGate.dapatkanInstance();

    // Buat permintaan persetujuan
    const req = approvalGate.buatPermintaan({
      tipeAksi: 'luncurkan_rilis_produksi',
      namaAplikasi: 'Aplikasi Nusantara',
      platform: 'android',
      versi: '1.0.0',
      versionCodeAtauBuild: 1,
      trackAtauChannel: 'production',
      berkasBinary: 'app.aab',
      ukuranBinaryKb: 1500,
      sha256Binary: 'sha256test',
      tujuanDistribusi: 'Google Play Store Production',
      dampakTindakan: 'Aplikasi akan tersedia untuk seluruh pengguna publik di Play Store.',
      akunTokoTujuan: 'nu***@nusantara.dev',
    });

    pastikan(req.status === 'menunggu', 'Status permintaan baru harus menunggu');
    pastikan(approvalGate.dapatkanAntreanMenunggu().length >= 1, 'Antrean persetujuan harus mencatat permintaan');

    const ringkasanTeks = approvalGate.formatRingkasanTeks(req);
    pastikan(ringkasanTeks.includes('PERSETUJUAN PUBLIKASI RILIS'), 'Ringkasan persetujuan harus memuat teks header');

    // Tolak permintaan pertama
    const okTolak = approvalGate.tolak(req.id, 'Uji coba penolakan rilis.');
    pastikan(okTolak, 'Penolakan rilis harus berhasil dicatat');

    // Pipeline Eksekusi
    const pipeline = new ReleasePipeline();
    const resPipeAuto = await pipeline.jalankan({
      platform: 'keduanya',
      otomatisSetujuiNonProduksi: true,
      modeSimulasi: true,
    });
    pastikan(resPipeAuto.totalTahap === 11, 'Pipeline harus memiliki 11 tahap');
    pastikan(resPipeAuto.sukses, 'Pipeline dengan auto-approve non-produksi harus berhasil');
    pastikan(resPipeAuto.tahapSelesai === 11, 'Seluruh 11 tahap harus selesai');

    // Mode live wajib gagal tertutup karena adapter build/signing/upload produksi belum tersedia.
    const pipelineLive = new ReleasePipeline();
    const resPipeLive = await pipelineLive.jalankan({ platform: 'keduanya' });
    pastikan(!resPipeLive.sukses && resPipeLive.statusAkhir === 'gagal', 'Pipeline live tanpa adapter nyata wajib gagal tertutup');
    pastikan(resPipeLive.daftarTahap[0]?.status === 'failed', 'Pipeline live wajib menghentikan tahap pertama yang belum tervalidasi');
    pastikan(!resPipeLive.membutuhkanPersetujuan, 'Pipeline yang gagal preflight tidak boleh membuat permintaan persetujuan rilis');

    // Pipeline dengan mode Hanya-Validasi
    const pipelineValOnly = new ReleasePipeline();
    const resValOnly = await pipelineValOnly.jalankan({
      platform: 'keduanya',
      hanyaValidasi: true,
      modeSimulasi: true,
    });
    pastikan(resValOnly.sukses, 'Pipeline hanya-validasi harus sukses');
    const tahapUpload = resValOnly.daftarTahap.find((t) => t.tahap === 'upload_toko');
    pastikan(tahapUpload?.status === 'skipped', 'Tahap upload toko harus dilewati pada mode validasi');

    // Rollback Planner
    const planRollback = RollbackPlanner.susunRencanaRollback({
      platform: 'android',
      versiBermasalah: '1.0.0',
      versionCodeBermasalah: 10,
      versiStabilSebelumnya: '0.9.0',
      trackAtauChannel: 'production',
    });
    pastikan(planRollback.versionCodeBaruWajib === 11, 'Versi baru rollback wajib menaikkan version code');
    pastikan(!planRollback.dapatDitarikLangsung, 'Harus menyatakan secara jujur toko aplikasi tidak bisa downgrade langsung');
    pastikan(planRollback.prosedurPemulihan.length >= 5, 'Harus menyediakan prosedur pemulihan langkah demi langkah');
  }

  // -------------------------------------------------------------------------
  // [6] Kepatuhan Toko (Compliance) & Kesiapan Rilis
  // -------------------------------------------------------------------------
  console.log('\n[6] Kepatuhan Toko & Kesiapan Rilis');
  {
    const auditKepatuhan = ComplianceValidator.periksaKepatuhan({
      packageName: 'id.nusantara.aplikasi',
      targetSdk: 34,
      privacyPolicyUrl: 'https://nusantara.dev/privasi',
      hasAccountCreation: true,
      hasAccountDeletionMechanism: true,
      declaredPermissions: ['android.permission.INTERNET'],
    });

    pastikan(auditKepatuhan.siapRilis, 'Audit kepatuhan penuh harus siap rilis');
    pastikan(auditKepatuhan.skorKepatuhan === 100, 'Skor kepatuhan harus 100%');

    // Kasus melanggar (tanpa URL privasi)
    const auditMelanggar = ComplianceValidator.periksaKepatuhan({
      packageName: 'id.nusantara.aplikasi',
      targetSdk: 34,
      privacyPolicyUrl: '', // Kosong
      hasAccountCreation: true,
      hasAccountDeletionMechanism: false,
      declaredPermissions: [],
    });
    pastikan(!auditMelanggar.siapRilis, 'Audit tanpa URL privasi harus berstatus tidak siap rilis');
    pastikan(auditMelanggar.melanggar >= 1, 'Harus ada pelanggaran yang dicatat');

    // Release Readiness
    const readiness = ReleaseReadiness.periksaKesiapan({
      apakahAdaBinaryAndroid: true,
      apakahAdaBinaryIOS: true,
      apakahSigningAndroidValid: true,
      apakahSigningIOSValid: true,
      apakahMetadataValid: true,
      laporanKepatuhan: auditKepatuhan,
    });
    pastikan(readiness.siapRilis, 'Kesiapan rilis harus SIAP');
    pastikan(readiness.statusPlatform.android === 'SIAP', 'Platform Android harus SIAP');
    pastikan(readiness.statusPlatform.ios === 'SIAP', 'Platform iOS harus SIAP');

    // Store Validator Facade
    const meta = AppMetadataManager.buatDefaultMetadata();
    const resKomprehensif = StoreValidator.validasiKomprehensif({
      metadata: meta,
      packageName: meta.aplikasiId,
      targetSdk: 34,
      apakahAdaAAB: true,
      apakahAdaArchiveIOS: true,
      apakahSigningAndroidValid: true,
      apakahSigningIOSValid: true,
    });
    pastikan(resKomprehensif.valid, 'Validasi komprehensif store validator harus valid');
  }

  // -------------------------------------------------------------------------
  // [7] Riwayat Audit & Laporan Publikasi
  // -------------------------------------------------------------------------
  console.log('\n[7] Riwayat Audit & Laporan Publikasi');
  {
    const historyMgr = PublishingHistoryManager.dapatkanInstance();
    historyMgr.bersihkanRiwayat();

    const entri = historyMgr.catatAksi({
      platform: 'android',
      versi: '1.0.0',
      versionCode: 1,
      trackAtauChannel: 'internal',
      status: 'sukses',
      aksi: 'UPLOAD_AAB_INTERNAL',
      namaBerkas: 'app.aab',
      sha256: 'abc123sha256',
      akunTarget: 'Google Play Internal',
      pesan: 'AAB berhasil diunggah ke track internal.',
      eksekutor: 'Test Runner',
      modeSandbox: true,
    });

    pastikan(entri.id.startsWith('pub_'), 'ID entri riwayat harus memiliki awalan pub_');
    pastikan(historyMgr.dapatkanRiwayat().length === 1, 'Riwayat harus mencatat 1 entri');

    // Laporan Publikasi
    const pub = PublishingManager.dapatkanInstance();
    const lap = pub.buatLaporanPublikasi();
    pastikan(lap.idLaporan.startsWith('lap_'), 'ID Laporan harus berawalan lap_');
    pastikan(lap.statusPublikasi === 'belum_dimulai', 'Laporan baru tidak boleh mengklaim siap sebelum validasi dijalankan');
    pastikan(lap.skorKepatuhan === 0, 'Skor kepatuhan awal harus nol sampai audit benar-benar dijalankan');
    pastikan(Object.keys(lap.berkasBinary).length === 0, 'Laporan awal tidak boleh mengarang lokasi artefak build');
    pastikan(lap.akunTujuanMasked === 'Belum dikonfigurasi', 'Laporan awal tidak boleh mengarang identitas akun toko');
    pastikan(lap.daftarPeringatan.length >= 2, 'Laporan awal harus menyatakan validasi dan unggahan belum diverifikasi');

    const md = PublishingReportGenerator.formatKeMarkdown(lap);
    pastikan(md.includes('LAPORAN PUBLIKASI RILIS APLIKASI (NUSANTARA)'), 'Markdown laporan harus memuat judul resmi');
    pastikan(!md.includes('private_key') && !md.includes('password'), 'Laporan tidak boleh memuat kata sandi rahasia');
  }

  // -------------------------------------------------------------------------
  // [8] Integrasi CLI Nusantara Mobile Store
  // -------------------------------------------------------------------------
  console.log('\n[8] Integrasi CLI Nusantara Mobile Store');
  {
    // nusantara mobile store periksa
    const kodePeriksa = MobileCLI.jalankan(['store', 'periksa']);
    pastikan(kodePeriksa === 0, 'Perintah CLI "store periksa" harus keluar kode 0');

    // nusantara mobile store koneksi android & ios
    const kodeKoneksiAndroid = MobileCLI.jalankan(['store', 'koneksi', 'android']);
    pastikan(kodeKoneksiAndroid === 1, 'CLI koneksi Android harus menolak status terhubung tanpa respons Google Play nyata');

    const kodeKoneksiIos = MobileCLI.jalankan(['store', 'koneksi', 'ios']);
    pastikan(kodeKoneksiIos === 1, 'CLI koneksi iOS harus menolak status terhubung tanpa respons App Store Connect nyata');

    const kodePlayUpload = MobileCLI.jalankan(['store', 'android', 'upload']);
    pastikan(kodePlayUpload === 1, 'CLI upload Android harus menolak klaim sukses sebelum terhubung ke GooglePlayClient');

    // nusantara mobile store android metadata, validasi, track
    const kodePlayMeta = MobileCLI.jalankan(['store', 'android', 'metadata']);
    pastikan(kodePlayMeta === 0, 'Perintah CLI "store android metadata" harus keluar kode 0');

    const kodePlayVal = MobileCLI.jalankan(['store', 'android', 'validasi']);
    pastikan(kodePlayVal === 0, 'Perintah CLI "store android validasi" harus keluar kode 0');

    const kodePlayTrack = MobileCLI.jalankan(['store', 'android', 'track']);
    pastikan(kodePlayTrack === 0, 'Perintah CLI "store android track" harus keluar kode 0');

    // nusantara mobile store android release production (tanpa --setujui harus ditolak)
    const kodePlayProdDitolak = MobileCLI.jalankan(['store', 'android', 'release', 'production']);
    pastikan(kodePlayProdDitolak === 1, 'Rilis production tanpa --setujui harus ditolak demi keamanan');

    // nusantara mobile store android release production (dengan --setujui harus berhasil)
    const kodePlayProdDisetujui = MobileCLI.jalankan(['store', 'android', 'release', 'production', '--setujui']);
    pastikan(kodePlayProdDisetujui === 1, 'Persetujuan CLI saja tidak boleh mengklaim rilis production terkirim tanpa permintaan API Google Play');

    // nusantara mobile store ios metadata, validasi, testflight
    const kodeIosMeta = MobileCLI.jalankan(['store', 'ios', 'metadata']);
    pastikan(kodeIosMeta === 0, 'Perintah CLI "store ios metadata" harus keluar kode 0');

    const kodeIosVal = MobileCLI.jalankan(['store', 'ios', 'validasi']);
    pastikan(kodeIosVal === 0, 'Perintah CLI "store ios validasi" harus keluar kode 0');

    const kodeIosTf = MobileCLI.jalankan(['store', 'ios', 'testflight']);
    pastikan(kodeIosTf === 1, 'CLI TestFlight harus tetap belum terkonfirmasi tanpa status build dari App Store Connect');

    // nusantara mobile store aset & release-notes
    const kodeAset = MobileCLI.jalankan(['store', 'aset']);
    pastikan(kodeAset === 0, 'Perintah CLI "store aset" harus keluar kode 0');

    const kodeNotes = MobileCLI.jalankan(['store', 'release-notes']);
    pastikan(kodeNotes === 0, 'Perintah CLI "store release-notes" harus keluar kode 0');

    // nusantara mobile store pipeline
    const kodePipePeriksa = MobileCLI.jalankan(['store', 'pipeline', 'periksa']);
    pastikan(kodePipePeriksa === 0, 'Perintah CLI "store pipeline periksa" harus keluar kode 0');

    const kodePipeRun = MobileCLI.jalankan(['store', 'pipeline', 'jalankan']);
    pastikan(kodePipeRun === 1, 'CLI sinkron wajib menolak eksekusi pipeline asinkron agar tidak mengklaim rilis palsu');

    // nusantara mobile store history & laporan
    const kodeHistory = MobileCLI.jalankan(['store', 'history']);
    pastikan(kodeHistory === 0, 'Perintah CLI "store history" harus keluar kode 0');

    const kodeLaporan = MobileCLI.jalankan(['store', 'laporan']);
    pastikan(kodeLaporan === 0, 'Perintah CLI "store laporan" harus keluar kode 0');
  }

  // -------------------------------------------------------------------------
  // [9] Eksekusi Program .nusantara (Standard Library std:mobile)
  // -------------------------------------------------------------------------
  console.log('\n[9] Eksekusi Program .nusantara (Standard Library std:mobile Store Integration)');
  {
    const kodeSumber = `
      gunakan "std:mobile" sebagai seluler
      
      program UjiPublikasiToko
      mulai
        // 1. Periksa kesiapan rilis toko
        kesiapan : peta = seluler.periksaKesiapanTokoMobile()
        tampilkan("Status Toko:", kesiapan["valid"])
        tampilkan("Skor Kesiapan:", kesiapan["skorKesiapan"])
        
        // 2. Buat catatan rilis otomatis
        catatan : peta = seluler.buatCatatanRilisMobile("1.0.0", 1)
        tampilkan("Versi Catatan:", catatan["versi"])
        
        // 3. Buat laporan publikasi
        laporan : peta = seluler.buatLaporanPublikasiMobile()
        tampilkan("Laporan ID:", laporan["applicationId"])
        tampilkan("Status Laporan:", laporan["status"])
      selesai
    `;

    const bufferOutput = new PenulisOutputBuffer();
    const interpreter = new Interpreter(bufferOutput);
    interpreter.jalankanKode(kodeSumber);

    const output = bufferOutput.dapatkanSeluruhTeks().join('\n');
    pastikan(output.includes('Status Toko: true') || output.includes('Status Toko: benar'), 'Program .nusantara harus memeriksa kesiapan toko');
    pastikan(output.includes('Versi Catatan: 1.0.0'), 'Program .nusantara harus menghasilkan catatan rilis');
    pastikan(output.includes('Laporan ID: id.nusantara.aplikasi'), 'Program .nusantara harus menghasilkan laporan publikasi');
  }

  // -------------------------------------------------------------------------
  // [10] Integrasi Loopback HTTP REST + Tanda Tangan Kriptografis JWT Nyata
  // -------------------------------------------------------------------------
  console.log('\n[10] Loopback HTTP REST Store API & Tanda Tangan Kriptografis JWT (RS256/ES256)');
  {
    const rsaPair = crypto.generateKeyPairSync('rsa', { modulusLength: 2048 });
    const rsaPubPem = rsaPair.publicKey.export({ type: 'spki', format: 'pem' }) as string;
    const rsaPrivPem = rsaPair.privateKey.export({ type: 'pkcs8', format: 'pem' }) as string;

    const ecPair = crypto.generateKeyPairSync('ec', { namedCurve: 'prime256v1' });
    const ecPubPem = ecPair.publicKey.export({ type: 'spki', format: 'pem' }) as string;
    const ecPrivPem = ecPair.privateKey.export({ type: 'pkcs8', format: 'pem' }) as string;

    const permintaanTercatat: string[] = [];
    const tmpAab = path.join(os.tmpdir(), `nusantara-p41-test-${Date.now()}.aab`);
    fs.writeFileSync(tmpAab, buatZipAABFixture([
      ['BundleConfig.pb', 'fixture-bundle-config'],
      ['base/manifest/AndroidManifest.xml', 'fixture-binary-manifest'],
      ['base/dex/classes.dex', 'fixture-dex-bytecode'],
    ]));

    const server = http.createServer((req, res) => {
      const urlPath = (req.url || '/').split('?')[0];
      const chunks: Buffer[] = [];
      req.on('data', (c) => chunks.push(c));
      req.on('end', () => {
        const bodyBuf = Buffer.concat(chunks);
        permintaanTercatat.push(`${req.method} ${urlPath}`);
        res.setHeader('Content-Type', 'application/json');

        // Google Play loopback endpoints
        if (req.method === 'POST' && urlPath === '/play/id.nusantara.test/edits') {
          const authHdr = String(req.headers['authorization'] || '');
          const token = authHdr.replace(/^Bearer\s+/, '');
          const okSig = token === 'loopback-oauth-access-token';
          if (!okSig) {
            res.statusCode = 401;
            res.end(JSON.stringify({ error: { message: 'Invalid RS256 JWT' } }));
            return;
          }
          res.statusCode = 200;
          res.end(JSON.stringify({ id: 'edit_live_9001' }));
          return;
        }

        if (req.method === 'POST' && urlPath === '/play/id.nusantara.test/edits/edit_live_9001/bundles') {
          res.statusCode = 200;
          res.end(JSON.stringify({ versionCode: 42, size: bodyBuf.length }));
          return;
        }

        if (req.method === 'PUT' && urlPath === '/play/id.nusantara.test/edits/edit_live_9001/tracks/internal') {
          res.statusCode = 200;
          res.end(JSON.stringify({ track: 'internal' }));
          return;
        }

        if (req.method === 'GET' && urlPath === '/play/id.nusantara.test/edits/edit_live_9001/tracks/internal') {
          res.statusCode = 200;
          res.end(JSON.stringify({ track: 'internal', releases: [{ versionCodes: ['42'], status: 'inProgress', releaseNotes: [{ language: 'id', text: 'Uji rilis internal' }] }] }));
          return;
        }

        if (req.method === 'POST' && urlPath === '/play/id.nusantara.test/edits/edit_live_9001:commit') {
          res.statusCode = 200;
          res.end(JSON.stringify({ committed: true }));
          return;
        }

        // App Store Connect loopback endpoints (verify ES256 ECDSA IEEE-P1363 JWT)
        if (urlPath.startsWith('/asc/')) {
          const authHdr = String(req.headers['authorization'] || '');
          const token = authHdr.replace(/^Bearer\s+/, '');
          const parts = token.split('.');
          const okEs256 = parts.length === 3 && crypto.verify(
            'sha256',
            Buffer.from(`${parts[0]}.${parts[1]}`),
            { key: ecPubPem, dsaEncoding: 'ieee-p1363' },
            Buffer.from(parts[2], 'base64url')
          );
          if (!okEs256) {
            res.statusCode = 401;
            res.end(JSON.stringify({ errors: [{ status: '401', title: 'Invalid ES256 JWT' }] }));
            return;
          }
          if (req.method === 'GET' && urlPath === '/asc/apps') {
            res.statusCode = 200;
            res.end(JSON.stringify({ data: [{ id: 'app_1', type: 'apps' }] }));
            return;
          }
          if (req.method === 'POST' && urlPath === '/asc/builds') {
            res.statusCode = 201;
            res.end(JSON.stringify({ accepted: true }));
            return;
          }
        }

        res.statusCode = 404;
        res.end(JSON.stringify({ error: 'Not Found' }));
      });
    });

    await new Promise<void>((resolve) => server.listen(0, '127.0.0.1', resolve));
    const addr = server.address() as any;

    try {
      const gpPreflight = new GooglePlayClient({
        applicationId: 'id.nusantara.test',
        packageName: 'id.nusantara.test',
        defaultTrack: 'internal',
        autoCommitEdit: false,
        endpointApi: `http://127.0.0.1:${addr.port}/play`,
        bearerTokenAkses: 'loopback-oauth-access-token',
      });
      const gagalAab = await gpPreflight.unggahAAB(tmpAab + '.missing', 41, '00'.repeat(32), 10, 'internal', false);
      pastikan(!gagalAab.sukses, 'AAB hilang harus ditolak saat preflight live');
      pastikan(!permintaanTercatat.includes('POST /play/id.nusantara.test/edits'), 'AAB yang gagal preflight tidak boleh membuat Google Play edit yatim');
      const tmpFakeAab = tmpAab + '.fake';
      fs.writeFileSync(tmpFakeAab, Buffer.from('PK\\x03\\x04AAB_TEST_PAYLOAD'));
      const fakeBytes = fs.readFileSync(tmpFakeAab);
      const fakeHash = crypto.createHash('sha256').update(fakeBytes).digest('hex');
      const fakeUpload = await gpPreflight.unggahAAB(tmpFakeAab, 45, fakeHash, fakeBytes.length, 'internal', false);
      pastikan(!fakeUpload.sukses, 'AAB ZIP palsu tanpa BundleConfig/DEX/manifest wajib ditolak');
      pastikan(!permintaanTercatat.includes('POST /play/id.nusantara.test/edits'), 'AAB palsu tidak boleh membuat Google Play edit yatim');
      fs.unlinkSync(tmpFakeAab);

      const gp = new GooglePlayClient({
        applicationId: 'id.nusantara.test',
        packageName: 'id.nusantara.test',
        defaultTrack: 'internal',
        autoCommitEdit: false,
        endpointApi: `http://127.0.0.1:${addr.port}/play`,
        kunciPrivatPem: rsaPrivPem,
        bearerTokenAkses: 'loopback-oauth-access-token',
      });

      const edit = await gp.buatEdit(false);
      pastikan(edit.sukses && edit.editId === 'edit_live_9001', 'GooglePlayClient buatEdit HTTP dengan Bearer OAuth eksplisit harus berhasil');

      const expectedBytes = fs.statSync(tmpAab).size;
      const expectedSha256 = crypto.createHash('sha256').update(fs.readFileSync(tmpAab)).digest('hex');
      const upload = await gp.unggahAAB(tmpAab, 42, expectedSha256, expectedBytes, 'internal', false);
      pastikan(upload.sukses && !upload.modeSandbox && upload.ukuranBytes === expectedBytes, 'GooglePlayClient unggahAAB HTTP octet-stream harus berhasil');
      const uploadHashSalah = await gp.unggahAAB(tmpAab, 43, '00'.repeat(32), expectedBytes, 'internal', false);
      pastikan(!uploadHashSalah.sukses, 'GooglePlayClient wajib menolak AAB dengan SHA-256 yang tidak cocok');
      const uploadBerkasHilang = await gp.unggahAAB(tmpAab + '.missing', 44, expectedSha256, expectedBytes, 'internal', false);
      pastikan(!uploadBerkasHilang.sukses, 'GooglePlayClient wajib menolak path AAB yang tidak ditemukan');


      const track = await gp.dapatkanStatusTrack('internal', false);
      pastikan(track.versionCodes[0] === 42 && track.status === 'inProgress', 'GooglePlayClient GET track HTTP harus mencerminkan status server');
      pastikan(track.releaseNotes.id === 'Uji rilis internal', 'Catatan rilis harus berasal dari respons API, bukan teks contoh');

      const gpTanpaEdit = new GooglePlayClient({
        applicationId: 'id.nusantara.test',
        packageName: 'id.nusantara.test',
        defaultTrack: 'internal',
        autoCommitEdit: false,
        endpointApi: `http://127.0.0.1:${addr.port}/play`,
        bearerTokenAkses: 'loopback-no-edit-token',
      });
      let statusTanpaEditDitolak = false;
      try {
        await gpTanpaEdit.dapatkanStatusTrack('internal', false);
      } catch {
        statusTanpaEditDitolak = true;
      }
      pastikan(statusTanpaEditDitolak, 'Status track live tanpa Edit ID tidak boleh memakai data simulasi');

      const committed = await gp.commitEdit(false);
      pastikan(committed.sukses, 'GooglePlayClient commitEdit HTTP harus berhasil');

      const asc = new AppStoreConnectClient({
        bundleId: 'id.nusantara.test',
        defaultChannel: 'testflight',
        endpointApi: `http://127.0.0.1:${addr.port}/asc`,
        kunciPrivatPem: ecPrivPem,
        issuerId: '57246542-96fe-1a63-e053-0824d011072a',
        keyId: '2X9R4HXF34',
      });

      const verifAsc = await asc.verifikasiAksesAPIHttp();
      pastikan(verifAsc.sukses && verifAsc.statusHTTP === 200, 'AppStoreConnectClient verifikasi ES256 JWT via HTTP GET /apps harus berhasil');

      const buildRes = await asc.unggahBuild('/tmp/app.ipa', '1.0.0', 42, 2048, 'sha256hex', false);
      pastikan(!buildRes.sukses && !buildRes.modeSandbox, 'AppStoreConnectClient tidak boleh mengklaim upload live berhasil tanpa Transporter nyata');
      pastikan(permintaanTercatat.includes('POST /play/id.nusantara.test/edits/edit_live_9001/bundles'), 'Server loopback harus menerima unggahan AAB nyata');
    } finally {
      if (fs.existsSync(tmpAab)) fs.unlinkSync(tmpAab);
      await new Promise<void>((resolve) => server.close(() => resolve()));
    }
  }

  // -------------------------------------------------------------------------
  // [11] Keamanan TLS Endpoint, Verifikasi Kriptografis JWT, & Gate App Store
  // -------------------------------------------------------------------------
  console.log('\n[11] Keamanan Endpoint TLS, JWT Verification, & Gate Rilis App Store');
  {
    let gpHttpDitolak = false;
    try {
      new GooglePlayClient({
        applicationId: 'id.nusantara.test',
        packageName: 'id.nusantara.test',
        defaultTrack: 'internal',
        autoCommitEdit: false,
        endpointApi: 'http://androidpublisher.external.example/v3',
      });
    } catch {
      gpHttpDitolak = true;
    }
    pastikan(gpHttpDitolak, 'GooglePlayClient wajib menolak endpoint HTTP eksternal tidak terenkripsi');
    let gpHostDitolak = false;
    try {
      new GooglePlayClient({
        applicationId: 'id.nusantara.test',
        packageName: 'id.nusantara.test',
        defaultTrack: 'internal',
        autoCommitEdit: false,
        endpointApi: 'https://androidpublisher.external.example/androidpublisher/v3/applications',
      });
    } catch {
      gpHostDitolak = true;
    }
    pastikan(gpHostDitolak, 'GooglePlayClient wajib menolak host HTTPS eksternal yang bukan Google resmi');

    let ascHostDitolak = false;
    try {
      new AppStoreConnectClient({
        bundleId: 'id.nusantara.test',
        defaultChannel: 'testflight',
        endpointApi: 'https://api.appstoreconnect.attacker.example/v1',
      });
    } catch {
      ascHostDitolak = true;
    }
    pastikan(ascHostDitolak, 'AppStoreConnectClient wajib menolak host HTTPS eksternal yang bukan Apple resmi');


    let ascCredDitolak = false;
    try {
      new AppStoreConnectClient({
        bundleId: 'id.nusantara.test',
        defaultChannel: 'testflight',
        endpointApi: 'https://user:secret@api.appstoreconnect.apple.com/v1',
      });
    } catch {
      ascCredDitolak = true;
    }
    pastikan(ascCredDitolak, 'AppStoreConnectClient wajib menolak kredensial tertanam pada URL');

    // Uji verifikasi RS256 & penolakan alg=none / tanda tangan terubah
    const rsa = crypto.generateKeyPairSync('rsa', { modulusLength: 2048 });
    const rsaPub = rsa.publicKey.export({ type: 'spki', format: 'pem' }) as string;
    const rsaPriv = rsa.privateKey.export({ type: 'pkcs8', format: 'pem' }) as string;
    const gpJwtClient = new GooglePlayClient({
      applicationId: 'id.nusantara.test',
      packageName: 'id.nusantara.test',
      serviceAccountEmail: 'ci-test@nusantara.invalid',
      defaultTrack: 'internal',
      autoCommitEdit: false,
    });
    const tokenRs = gpJwtClient.buatAssertionJWTRS256(rsaPriv);
    const vRsOk = GooglePlayClient.verifikasiAssertionJWTRS256(tokenRs, rsaPub, 'https://oauth2.googleapis.com/token');
    pastikan(vRsOk.valid, 'Verifikasi JWT RS256 sah wajib lulus');

    const partsRs = tokenRs.split('.');
    const algNoneToken = `${Buffer.from(JSON.stringify({ alg: 'none', typ: 'JWT' })).toString('base64url')}.${partsRs[1]}.`;
    const vRsNone = GooglePlayClient.verifikasiAssertionJWTRS256(algNoneToken, rsaPub);
    pastikan(!vRsNone.valid, 'Algoritma JWT alg=none wajib ditolak');

    const vRsWrongAud = GooglePlayClient.verifikasiAssertionJWTRS256(tokenRs, rsaPub, 'https://wrong-aud.example');
    pastikan(!vRsWrongAud.valid, 'Audience JWT yang tidak cocok wajib ditolak');

    // Uji verifikasi ES256 & tamper payload
    const ec = crypto.generateKeyPairSync('ec', { namedCurve: 'prime256v1' });
    const ecPub = ec.publicKey.export({ type: 'spki', format: 'pem' }) as string;
    const ecPriv = ec.privateKey.export({ type: 'pkcs8', format: 'pem' }) as string;
    const ascJwtClient = new AppStoreConnectClient({
      bundleId: 'id.nusantara.test',
      defaultChannel: 'testflight',
      kunciPrivatPem: ecPriv,
      issuerId: '57246542-96fe-1a63-e053-0824d011072a',
      keyId: '2X9R4HXF34',
    });
    const tokenEs = ascJwtClient.buatDanTandaTanganiJWT();
    const vEsOk = AppStoreConnectClient.verifikasiJWTES256(tokenEs, ecPub, 'appstoreconnect-v1');
    pastikan(vEsOk.valid, 'Verifikasi JWT ES256 sah wajib lulus');
    const statusServer = http.createServer((req, res) => {
      const auth = String(req.headers.authorization || '');
      const url = new URL(req.url || '/', 'http://127.0.0.1');
      res.setHeader('Content-Type', 'application/json');
      const tokenMasuk = auth.replace(/^Bearer\s+/, '');
      const bagianJWT = tokenMasuk.split('.');
      const jwtSah = bagianJWT.length === 3 && crypto.verify(
        'sha256',
        Buffer.from(`${bagianJWT[0]}.${bagianJWT[1]}`),
        { key: ecPub, dsaEncoding: 'ieee-p1363' },
        Buffer.from(bagianJWT[2], 'base64url')
      );
      if (!jwtSah || url.pathname !== '/v1/builds' ||
          url.searchParams.get('filter[app]') !== 'app-123' ||
          url.searchParams.get('filter[version]') !== '1.0.0' ||
          ![ '42', '43' ].includes(url.searchParams.get('filter[build]') || '')) {
        res.statusCode = 401;
        res.end(JSON.stringify({ errors: [{ title: 'Unauthorized or invalid build filter' }] }));
        return;
      }
      res.end(JSON.stringify({ data: url.searchParams.get('filter[build]') === '42' ? [{
        type: 'builds', id: 'build-42',
        attributes: { version: '1.0.0', buildNumber: '42', processingState: 'VALID' }
      }] : [] }));
    });
    await new Promise<void>((resolve) => statusServer.listen(0, '127.0.0.1', resolve));
    const statusAddr = statusServer.address() as any;
    try {
      const ascStatusLive = new AppStoreConnectClient({
        bundleId: 'id.nusantara.test',
        appStoreConnectAppId: 'app-123',
        defaultChannel: 'testflight',
        endpointApi: `http://127.0.0.1:${statusAddr.port}/v1`,
        kunciPrivatPem: ecPriv,
        issuerId: '57246542-96fe-1a63-e053-0824d011072a',
        keyId: '2X9R4HXF34',
      });
      const statusValid = await ascStatusLive.periksaStatusBuild('1.0.0', 42);
      pastikan(statusValid.status === 'processed' && statusValid.siapTestFlight,
        'Status build TestFlight harus berasal dari respons App Store Connect yang cocok');
      let buildTidakDitemukanDitolak = false;
      try { await ascStatusLive.periksaStatusBuild('1.0.0', 43); }
      catch { buildTidakDitemukanDitolak = true; }
      pastikan(buildTidakDitemukanDitolak,
        'Build yang tidak ditemukan tidak boleh dilaporkan processing atau siap TestFlight');
    } finally {
      await new Promise<void>((resolve, reject) => statusServer.close((err) => err ? reject(err) : resolve()));
    }
    let appIdWajib = false;
    try { await ascJwtClient.periksaStatusBuild('1.0.0', 42); }
    catch { appIdWajib = true; }
    pastikan(appIdWajib, 'Status build live wajib menolak konfigurasi tanpa App Store Connect App ID');

    let placeholderAscDitolak = false;
    try {
      const ascTanpaKredensial = new AppStoreConnectClient({
        bundleId: 'id.nusantara.test',
        defaultChannel: 'testflight',
      });
      ascTanpaKredensial.buatDanTandaTanganiJWT();
    } catch {
      placeholderAscDitolak = true;
    }
    pastikan(placeholderAscDitolak, 'JWT App Store Connect wajib menolak Issuer ID/Key ID contoh atau kosong');


    const esParts = tokenEs.split('.');
    const tamperedPayload = Buffer.from(JSON.stringify({ iss: 'attacker', exp: Math.floor(Date.now() / 1000) + 999, aud: 'appstoreconnect-v1' })).toString('base64url');
    const vEsTamper = AppStoreConnectClient.verifikasiJWTES256(`${esParts[0]}.${tamperedPayload}.${esParts[2]}`, ecPub);
    pastikan(!vEsTamper.valid, 'Manipulasi payload JWT ES256 wajib gagal verifikasi kriptografis');

    // Gate persetujuan tidak boleh terlewat untuk channelIOS='appstore'
    const pipeIosProd = new ReleasePipeline();
    const resIosProd = await pipeIosProd.jalankan({
      platform: 'ios',
      channelIOS: 'appstore',
      otomatisSetujuiNonProduksi: true,
      modeSimulasi: true,
    });
    pastikan(
      resIosProd.membutuhkanPersetujuan && resIosProd.statusAkhir === 'menunggu_persetujuan',
      'Pipeline App Store produksi wajib menuntut persetujuan eksplisit walau otomatisSetujuiNonProduksi=true'
    );

    // Uji GooglePlayClient tidak menutup-nutupi kegagalan HTTP GET/PUT track saat live mode
    const errSrv = http.createServer((req, res) => {
      res.statusCode = req.method === 'POST' && (req.url || '').endsWith('/edits') ? 200 : 500;
      res.setHeader('Content-Type', 'application/json');
      res.end(res.statusCode === 200 ? JSON.stringify({ id: 'e_err' }) : JSON.stringify({ error: 'Track rejected' }));
    });
    await new Promise<void>((r) => errSrv.listen(0, '127.0.0.1', r));
    const errAddr = errSrv.address() as any;
    try {
      const gpErr = new GooglePlayClient({
        applicationId: 'id.nusantara.test',
        packageName: 'id.nusantara.test',
        defaultTrack: 'internal',
        autoCommitEdit: false,
        endpointApi: `http://127.0.0.1:${errAddr.port}/play`,
        bearerTokenAkses: 'loopback-error-test-token',
      });
      const editErr = await gpErr.buatEdit(false);
      pastikan(editErr.sukses, 'Fixture HTTP 500 harus memiliki Edit aktif sebelum menguji kegagalan GET track');
      let threwStatus = false;
      try {
        await gpErr.dapatkanStatusTrack('internal', false);
      } catch {
        threwStatus = true;
      }
      pastikan(threwStatus, 'GooglePlayClient.dapatkanStatusTrack mode live wajib gagal jujur saat HTTP 500');
    } finally {
      await new Promise<void>((r) => errSrv.close(() => r()));
    }

    // CLI sinkron tidak boleh mengarang status koneksi, status TestFlight, atau upload IPA.
    pastikan(MobileCLI.jalankan(['store', 'koneksi', 'android']) === 1, 'CLI koneksi Google Play harus tetap belum diverifikasi tanpa respons API nyata');
    pastikan(MobileCLI.jalankan(['store', 'ios', 'testflight']) === 1, 'CLI TestFlight harus menolak klaim siap tanpa konfirmasi App Store Connect');
    pastikan(MobileCLI.jalankan(['store', 'ios', 'upload']) === 1, 'Dispatcher sinkron harus menolak upload IPA agar tidak mengklaim selesai sebelum Transporter');
    pastikan(await MobileCLI.jalankanAsinkron(['store', 'ios', 'upload']) === 2, 'CLI asinkron harus menolak argumen upload IPA yang belum lengkap sebelum menjalankan Transporter');
    const cliUtama = new NusantaraCLI({ log: () => undefined, error: () => undefined });
    pastikan(await cliUtama.jalankanAsinkron(['mobile', 'store', 'ios', 'upload']) === 2,
      'Dispatcher utama nusantara mobile harus meneruskan upload IPA ke jalur asinkron');
    pastikan(await MobileCLI.jalankanAsinkron(['store', 'ios', 'upload', 'app.ipa', 'versi-salah', '1']) === 2, 'CLI asinkron harus menolak format versi yang tidak sah sebelum menjalankan Transporter');
    let pesanVersiSah = '';
    const errorAsli = console.error;
    console.error = (...args: any[]) => { pesanVersiSah += args.join(' '); };
    try {
      const kodeVersiSah = await MobileCLI.jalankanAsinkron([
        'store', 'ios', 'upload', '__berkas_tidak_ada__.ipa', '1.2.3', '1'
      ]);
      pastikan(kodeVersiSah === 2 && pesanVersiSah.includes('Berkas IPA tidak dapat divalidasi'),
        'CLI asinkron harus menerima semver sah dan melanjutkan ke validasi berkas IPA');
    } finally {
      console.error = errorAsli;
    }

    const logRedacted = SecretProvider.bersihkanLogDariRahasia('GET /cb?token=secret123&ok=1');
    pastikan(!logRedacted.includes('secret123'), 'SecretProvider.bersihkanLogDariRahasia wajib menyensor token query string');
  }

  console.log('\n======================================================================');
  console.log(`HASIL PENGUJIAN FASE 41: ${ujiLulus}/${totalUji} LULUS`);
  console.log('Semua pengujian Fase 41 BERHASIL 100%!');
  console.log('======================================================================\n');
}

jalankanSemuaPengujianFase41().catch((err) => {
  console.error('Fatal error during test:', err);
  process.exit(1);
});
