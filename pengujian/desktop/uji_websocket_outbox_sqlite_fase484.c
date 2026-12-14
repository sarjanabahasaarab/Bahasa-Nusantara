/* SPDX-License-Identifier: Apache-2.0 — Uji Fase 484/490 */
#define _POSIX_C_SOURCE 200809L
#include "../../native/desktop/linux/websocket_outbox_sqlite.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct { int count; char ids[4][32]; int attempts[4]; } Seen;
static int visit(const NusantaraOutboxRecord *r, void *ctx) {
  Seen *s = (Seen *)ctx;
  if (s->count < 4) {
    snprintf(s->ids[s->count], sizeof(s->ids[s->count]), "%s", r->message_id);
    s->attempts[s->count] = r->attempts;
  }
  s->count++;
  return 0;
}
int main(void) {
  char path[] = "/tmp/nusantara-outbox-484-XXXXXX";
  int fd = mkstemp(path);
  assert(fd >= 0); close(fd); unlink(path);
  sqlite3 *db = NULL;
  assert(nusantara_outbox_open(path, &db) == NUSANTARA_OUTBOX_OK);
  assert(db != NULL);
  struct stat st;
  assert(stat(path, &st) == 0);
  assert((st.st_mode & 0777) == 0600);

  NusantaraOutboxRecord a = {"akun-a","pesan-2","pesan_baru","ruang","{\\"teks\\":\\"dua\\"}",200,0};
  NusantaraOutboxRecord b = {"akun-a","pesan-1","pesan_baru","ruang","{\\"teks\\":\\"satu\\"}",100,1};
  NusantaraOutboxRecord other = {"akun-b","pesan-1","pesan_baru","ruang","{\\"teks\\":\\"akun lain\\"}",90,0};
  assert(nusantara_outbox_save(db, &a) == NUSANTARA_OUTBOX_OK);
  assert(nusantara_outbox_save(db, &b) == NUSANTARA_OUTBOX_OK);
  assert(nusantara_outbox_save(db, &other) == NUSANTARA_OUTBOX_OK);
  assert(nusantara_outbox_save(db, &a) == NUSANTARA_OUTBOX_OK); /* idempotent retry */

  NusantaraOutboxRecord retry_high = {"akun-a","pesan-2","pesan_baru","ruang","{\\"teks\\":\\"dua\\"}",200,5};
  NusantaraOutboxRecord retry_stale = {"akun-a","pesan-2","pesan_baru","ruang","{\\"teks\\":\\"dua\\"}",200,2};
  assert(nusantara_outbox_save(db, &retry_high) == NUSANTARA_OUTBOX_OK);
  assert(nusantara_outbox_save(db, &retry_stale) == NUSANTARA_OUTBOX_OK); /* tidak boleh mundur */

  NusantaraOutboxRecord conflict = {"akun-a","pesan-2","pesan_baru","ruang","{\\"teks\\":\\"berubah\\"}",200,9};
  assert(nusantara_outbox_save(db, &conflict) == NUSANTARA_OUTBOX_CONFLICT);

  Seen seen = {0};
  assert(nusantara_outbox_list(db, "akun-a", visit, &seen) == NUSANTARA_OUTBOX_OK);
  assert(seen.count == 2);
  assert(strcmp(seen.ids[0], "pesan-1") == 0 && strcmp(seen.ids[1], "pesan-2") == 0);
  assert(seen.attempts[0] == 1 && seen.attempts[1] == 5);
  int count = -1;
  assert(nusantara_outbox_count(db, "akun-a", &count) == NUSANTARA_OUTBOX_OK && count == 2);
  int deleted = 0;
  assert(nusantara_outbox_delete(db, "akun-a", "pesan-1", &deleted) == NUSANTARA_OUTBOX_OK && deleted == 1);
  assert(nusantara_outbox_delete(db, "akun-a", "pesan-1", &deleted) == NUSANTARA_OUTBOX_OK && deleted == 0);
  assert(nusantara_outbox_count(db, "akun-b", &count) == NUSANTARA_OUTBOX_OK && count == 1);

  NusantaraOutboxRecord invalid = {"akun-a","id","acara","ruang","{}",-1,0};
  assert(nusantara_outbox_save(db, &invalid) == NUSANTARA_OUTBOX_INVALID);
  assert(nusantara_outbox_save(db, NULL) == NUSANTARA_OUTBOX_INVALID);
  nusantara_outbox_close(db);
  unlink(path);
  char wal[128], shm[128];
  snprintf(wal, sizeof(wal), "%s-wal", path); unlink(wal);
  snprintf(shm, sizeof(shm), "%s-shm", path); unlink(shm);
  puts("Fase 490: pengujian outbox SQLite Desktop lulus.");
  return 0;
}
