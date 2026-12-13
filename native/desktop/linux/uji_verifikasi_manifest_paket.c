#define _GNU_SOURCE
#include "verifikasi_manifest_paket.h"
#include <openssl/evp.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#define CEK(x,n) do { checks++; if (!(x)) { fprintf(stderr, "GAGAL: %s\n", n); return 1; } } while (0)
static int signer(EVP_PKEY *key, const unsigned char *msg, size_t len, unsigned char sig[64]);
static int tulis_policy(const char *path, const char *key_id, const char *status, long long mulai, long long akhir, EVP_PKEY *root_key) {
  char json[512];
  int n = snprintf(json, sizeof(json),
    "{\"format\":\"NUSANTARA-TRUST-KEY-POLICY-V1\",\"penerbitId\":\"nusantara-resmi\",\"kunciId\":\"rilis-utama-1\",\"status\":\"%s\",\"berlakuMulaiUnix\":%lld,\"berlakuSampaiUnix\":%lld}",
    status, mulai, akhir);
  int fd = open(path, O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0600);
  if (fd < 0) return 0;
  ssize_t wrote = write(fd, json, (size_t)n);
  int closed = close(fd);
  if (n <= 0 || wrote != n || closed != 0) return 0;
  unsigned char sig[64];
  if (!signer(root_key, (const unsigned char *)json, (size_t)n, sig)) return 0;
  char sigpath[1024];
  int m = snprintf(sigpath, sizeof(sigpath), "%s.sig", path);
  if (m <= 0 || (size_t)m >= sizeof(sigpath)) return 0;
  fd = open(sigpath, O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0600);
  if (fd < 0) return 0;
  wrote = write(fd, sig, sizeof(sig));
  closed = close(fd);
  return wrote == (ssize_t)sizeof(sig) && closed == 0;
}
static int signer(EVP_PKEY *key, const unsigned char *msg, size_t len, unsigned char sig[64]) {
  EVP_MD_CTX *ctx = EVP_MD_CTX_new(); size_t n = 64;
  int ok = ctx && EVP_DigestSignInit(ctx, NULL, NULL, NULL, key) == 1 &&
    EVP_DigestSign(ctx, sig, &n, msg, len) == 1 && n == 64;
  EVP_MD_CTX_free(ctx); return ok;
}
int main(void) {
  int checks = 0;
  const unsigned char package[] = "contoh-paket-nusantara";
  unsigned char digest[EVP_MAX_MD_SIZE]; unsigned int digest_len=0;
  CEK(EVP_Digest(package,sizeof(package)-1,digest,&digest_len,EVP_sha256(),NULL)==1 && digest_len==32,"hitung hash paket uji");
  char hex[65]; for (int i=0;i<32;i++) sprintf(hex+i*2,"%02x",digest[i]);
  char manifest[512];
  int n = snprintf(manifest,sizeof(manifest),
    "{\"format\":\"NUSANTARA-PACKAGE-MANIFEST-V1\",\"sha256\":\"%s\",\"ukuranByte\":%zu,\"penerbitId\":\"nusantara-resmi\",\"kunciId\":\"rilis-utama-1\"}",hex,sizeof(package)-1);
  EVP_PKEY_CTX *kg=EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519,NULL);
  EVP_PKEY *key=NULL; CEK(kg && EVP_PKEY_keygen_init(kg)==1 && EVP_PKEY_keygen(kg,&key)==1,"buat kunci uji");
  EVP_PKEY_CTX_free(kg);
  unsigned char pub[32],sig[64]; size_t pub_len=32;
  CEK(EVP_PKEY_get_raw_public_key(key,pub,&pub_len)==1 && pub_len==32,"ambil kunci publik");
  CEK(n>0 && signer(key,(unsigned char*)manifest,(size_t)n,sig),"tanda tangani manifest");
  CEK(nusantara_manifest_paket_verifikasi((unsigned char*)manifest,n,sig,64,pub,32,package,sizeof(package)-1)==NUSANTARA_MANIFEST_VALID,"manifest dan paket valid");
  const unsigned char package_palsu[] = "contoh-paket-nusantarb";
  CEK(sizeof(package_palsu)-1 == sizeof(package)-1,"fixture paket palsu berukuran sama");
  CEK(nusantara_manifest_paket_verifikasi((unsigned char*)manifest,n,sig,64,pub,32,package_palsu,sizeof(package_palsu)-1)==NUSANTARA_MANIFEST_PACKAGE_MISMATCH,"paket berbeda dengan ukuran sama ditolak");
  char *publisher_field = strstr(manifest, "nusantara-resmi");
  CEK(publisher_field != NULL,"temukan identitas penerbit");
  publisher_field[0] = 'N';
  CEK(nusantara_manifest_paket_verifikasi((unsigned char*)manifest,n,sig,64,pub,32,package,sizeof(package)-1)==NUSANTARA_MANIFEST_SIGNATURE_INVALID,"manifest yang diubah ditolak");
  publisher_field[0] = 'n';
  CEK(nusantara_manifest_paket_verifikasi((unsigned char*)manifest,n,sig,64,pub,32,package,sizeof(package)-1)==NUSANTARA_MANIFEST_VALID,"byte manifest asli kembali valid");
  CEK(nusantara_manifest_paket_verifikasi((unsigned char*)manifest,n,sig,63,pub,32,package,sizeof(package)-1)==NUSANTARA_MANIFEST_INPUT_INVALID,"signature pendek ditolak");
  CEK(nusantara_manifest_paket_verifikasi((unsigned char*)manifest,n,sig,64,pub,31,package,sizeof(package)-1)==NUSANTARA_MANIFEST_INPUT_INVALID,"kunci pendek ditolak");
  const unsigned char malformed[]="{";
  CEK(nusantara_manifest_paket_verifikasi(malformed,1,sig,64,pub,32,package,sizeof(package)-1)==NUSANTARA_MANIFEST_FORMAT_INVALID,"JSON rusak ditolak");
  const unsigned char wrong_format[]="{\"format\":\"LAIN\",\"sha256\":\"0000000000000000000000000000000000000000000000000000000000000000\",\"ukuranByte\":1,\"penerbitId\":\"p\",\"kunciId\":\"k\"}";
  CEK(nusantara_manifest_paket_verifikasi(wrong_format,sizeof(wrong_format)-1,sig,64,pub,32,package,sizeof(package)-1)==NUSANTARA_MANIFEST_FORMAT_INVALID,"format asing ditolak");
  char direktori[]="/tmp/nusantara-trust-XXXXXX";
  CEK(mkdtemp(direktori)!=NULL,"buat direktori trust store sementara");
  char nama_kunci[512]; snprintf(nama_kunci,sizeof(nama_kunci),"%s/nusantara-resmi--rilis-utama-1.pub",direktori);
  int key_fd=open(nama_kunci,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0600);
  CEK(key_fd>=0,"buat berkas kunci penerbit");
  CEK(write(key_fd,pub,32)==32,"tulis kunci publik mentah");
  CEK(close(key_fd)==0,"tutup berkas kunci publik");
  EVP_PKEY_CTX *root_gen = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
  EVP_PKEY *root_key = NULL;
  CEK(root_gen && EVP_PKEY_keygen_init(root_gen)==1 && EVP_PKEY_keygen(root_gen,&root_key)==1,"buat root metadata key uji");
  EVP_PKEY_CTX_free(root_gen);
  unsigned char root_pub[32]; size_t root_pub_len=sizeof(root_pub);
  CEK(EVP_PKEY_get_raw_public_key(root_key,root_pub,&root_pub_len)==1 && root_pub_len==32,"ambil root metadata public key");
  char root_path[512]; snprintf(root_path,sizeof(root_path),"%s/root-metadata.pub",direktori);
  int root_fd=open(root_path,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0600);
  CEK(root_fd>=0 && write(root_fd,root_pub,32)==32 && close(root_fd)==0,"pasang root metadata public key");
  char nama_policy[512]; snprintf(nama_policy,sizeof(nama_policy),"%s/nusantara-resmi--rilis-utama-1.policy",direktori);
  CEK(tulis_policy(nama_policy,"rilis-utama-1","aktif",100,200,root_key),"buat kebijakan kunci aktif");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),150)==NUSANTARA_MANIFEST_VALID,"kunci aktif dengan kebijakan bertanda tangan diterima");
  char sigpath[1024]; snprintf(sigpath,sizeof(sigpath),"%s.sig",nama_policy);
  int sig_fd=open(sigpath,O_RDWR|O_CLOEXEC);
  unsigned char original_sig[64], changed_sig[64];
  CEK(sig_fd>=0 && read(sig_fd,original_sig,64)==64,"baca tanda tangan kebijakan");
  memcpy(changed_sig,original_sig,64); changed_sig[0]^=0x01;
  CEK(lseek(sig_fd,0,SEEK_SET)==0 && write(sig_fd,changed_sig,64)==64 && close(sig_fd)==0,"ubah tanda tangan kebijakan untuk uji");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),150)==NUSANTARA_MANIFEST_KEY_POLICY_INVALID,"tanda tangan kebijakan palsu ditolak");
  CEK(tulis_policy(nama_policy,"rilis-utama-1","aktif",100,200,root_key),"pulihkan kebijakan bertanda tangan");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),99)==NUSANTARA_MANIFEST_KEY_NOT_YET_VALID,"kunci sebelum masa berlaku ditolak");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),200)==NUSANTARA_MANIFEST_KEY_EXPIRED,"kunci setelah masa berlaku ditolak");
  CEK(tulis_policy(nama_policy,"rilis-utama-1","dicabut",100,300,root_key),"ubah kebijakan menjadi dicabut");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),150)==NUSANTARA_MANIFEST_KEY_REVOKED,"kunci dicabut selalu ditolak");
  CEK(tulis_policy(nama_policy,"rilis-utama-1","aktif",100,200,root_key),"aktifkan kembali kunci untuk pengujian berikutnya");
  char manifest_kunci_hilang[512]; memcpy(manifest_kunci_hilang,manifest,(size_t)n+1);
  char *key_field=strstr(manifest_kunci_hilang,"rilis-utama-1");
  CEK(key_field!=NULL,"temukan ID kunci dalam manifest");
  memcpy(key_field,"kunci-hilang1",13);
  char policy_kunci_hilang[512]; snprintf(policy_kunci_hilang,sizeof(policy_kunci_hilang),"%s/nusantara-resmi--kunci-hilang1.policy",direktori);
  CEK(tulis_policy(policy_kunci_hilang,"kunci-hilang1","aktif",100,200,root_key),"buat kebijakan bertanda tangan untuk ID kunci yang tidak memiliki kunci publik");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest_kunci_hilang,n,sig,64,package,sizeof(package)-1,direktori,getuid(),150)==NUSANTARA_MANIFEST_TRUSTED_KEY_NOT_FOUND,"ID kunci yang tidak terdaftar ditolak");
  CEK(unlink(nama_kunci)==0 && symlink("/etc/passwd",nama_kunci)==0,"buat symlink uji");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),150)==NUSANTARA_MANIFEST_TRUST_STORE_INVALID,"symlink kunci ditolak");
  CEK(unlink(nama_kunci)==0,"hapus symlink uji");
  key_fd=open(nama_kunci,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0600);
  CEK(key_fd>=0,"buat kunci uji untuk izin");
  CEK(write(key_fd,pub,32)==32 && close(key_fd)==0,"isi kunci uji izin");
  CEK(chmod(nama_kunci,0666)==0,"atur izin kunci tidak aman");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),150)==NUSANTARA_MANIFEST_TRUST_STORE_INVALID,"kunci writable group/others ditolak");
  char missing_policy_sig[1024]; snprintf(missing_policy_sig,sizeof(missing_policy_sig),"%s.sig",policy_kunci_hilang);
  unlink(nama_kunci); unlink(nama_policy); unlink(sigpath); unlink(policy_kunci_hilang); unlink(missing_policy_sig); unlink(root_path); rmdir(direktori);
  EVP_PKEY_free(root_key);
  EVP_PKEY_free(key);
  printf("Fase 414 — tanda tangan root metadata kebijakan trust store: LULUS (%d pemeriksaan).\n",checks);
  return 0;
}
