/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_DESKTOP_WEBSOCKET_OUTBOX_H
#define NUSANTARA_DESKTOP_WEBSOCKET_OUTBOX_H

#include <stdint.h>
#include <sqlite3.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUSANTARA_OUTBOX_MAX_TEXT 512
#define NUSANTARA_OUTBOX_MAX_PAYLOAD (1024u * 1024u)

typedef struct {
  const char *user_id;
  const char *message_id;
  const char *event_name;
  const char *room_name;
  const char *payload_json;
  int64_t created_at;
  int attempts;
} NusantaraOutboxRecord;

typedef int (*NusantaraOutboxVisitor)(const NusantaraOutboxRecord *record, void *context);

typedef enum {
  NUSANTARA_OUTBOX_OK = 0,
  NUSANTARA_OUTBOX_INVALID = 1,
  NUSANTARA_OUTBOX_CONFLICT = 2,
  NUSANTARA_OUTBOX_DATABASE_ERROR = 3
} NusantaraOutboxStatus;

NusantaraOutboxStatus nusantara_outbox_open(const char *database_path, sqlite3 **database);
void nusantara_outbox_close(sqlite3 *database);
NusantaraOutboxStatus nusantara_outbox_save(sqlite3 *database, const NusantaraOutboxRecord *record);
NusantaraOutboxStatus nusantara_outbox_list(sqlite3 *database, const char *user_id,
                                            NusantaraOutboxVisitor visitor, void *context);
NusantaraOutboxStatus nusantara_outbox_delete(sqlite3 *database, const char *user_id,
                                              const char *message_id, int *deleted);
NusantaraOutboxStatus nusantara_outbox_count(sqlite3 *database, const char *user_id,
                                             int *count);

#ifdef __cplusplus
}
#endif
#endif
