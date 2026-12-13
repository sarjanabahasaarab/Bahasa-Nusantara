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
static int tulis_policy(const char *path, const char *status, long long mulai, long long akhir) {
  char json[512];
  int n = snprintf(json, sizeof(json),
    "{\\"format\\":\\"NUSANTARA-TRUST-KEY-POLICY-V1\\",\\"penerbitId\\":\\"nusantara-resmi\\",\\"kunciId\\":\\"rilis-utama-1\\",\\"status\\":\\"%s\\",\\"berlakuMulaiUnix\\":%lld,\\"berlakuSampaiUnix\\":%lld}",
    status, mulai, akhir);
  int fd = open(path, O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC, 0600);
  if (fd < 0) return 0;
  ssize_t wrote = write(fd, json, (size_t)n);
  int closed = close(fd);
  return n > 0 && wrote == n && closed == 0;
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
  CEK(nusantara_manifest_paket_verifikasi((unsigned char*)manifest,n,sig,64,pub,32,(unsigned char*)"paket-palsu",11)==NUSANTARA_MANIFEST_PACKAGE_MISMATCH,"paket berbeda ditolak");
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
  char nama_policy[512]; snprintf(nama_policy,sizeof(nama_policy),"%s/nusantara-resmi--rilis-utama-1.policy",direktori);
  CEK(tulis_policy(nama_policy,"aktif",100,200),"buat kebijakan kunci aktif");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),150)==NUSANTARA_MANIFEST_VALID,"kunci aktif dalam masa berlaku diterima");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),99)==NUSANTARA_MANIFEST_KEY_NOT_YET_VALID,"kunci sebelum masa berlaku ditolak");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),200)==NUSANTARA_MANIFEST_KEY_EXPIRED,"kunci setelah masa berlaku ditolak");
  CEK(tulis_policy(nama_policy,"dicabut",100,300),"ubah kebijakan menjadi dicabut");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid(),150)==NUSANTARA_MANIFEST_KEY_REVOKED,"kunci dicabut selalu ditolak");
  CEK(tulis_policy(nama_policy,"aktif",100,200),"aktifkan kembali kunci untuk pengujian berikutnya");
  char manifest_kunci_hilang[512]; memcpy(manifest_kunci_hilang,manifest,(size_t)n+1);
  char *key_field=strstr(manifest_kunci_hilang,"rilis-utama-1");
  CEK(key_field!=NULL,"temukan ID kunci dalam manifest");
  memcpy(key_field,"kunci-hilang1",13);
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store((unsigned char*)manifest_kunci_hilang,n,sig,64,package,sizeof(package)-1,direktori,getuid())==NUSANTARA_MANIFEST_TRUSTED_KEY_NOT_FOUND,"ID kunci yang tidak terdaftar ditolak");
  CEK(unlink(nama_kunci)==0 && symlink("/etc/passwd",nama_kunci)==0,"buat symlink uji");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid())==NUSANTARA_MANIFEST_TRUST_STORE_INVALID,"symlink kunci ditolak");
  CEK(unlink(nama_kunci)==0,"hapus symlink uji");
  key_fd=open(nama_kunci,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0600);
  CEK(key_fd>=0,"buat kunci uji untuk izin");
  CEK(write(key_fd,pub,32)==32 && close(key_fd)==0,"isi kunci uji izin");
  CEK(chmod(nama_kunci,0666)==0,"atur izin kunci tidak aman");
  CEK(nusantara_manifest_paket_verifikasi_dengan_trust_store((unsigned char*)manifest,n,sig,64,package,sizeof(package)-1,direktori,getuid())==NUSANTARA_MANIFEST_TRUST_STORE_INVALID,"kunci writable group/others ditolak");
  unlink(nama_kunci); unlink(nama_policy); rmdir(direktori);
  EVP_PKEY_free(key);
  printf("Fase 413 — kebijakan siklus hidup kunci penerbit: LULUS (%d pemeriksaan).\n",checks);
  return 0;
}
