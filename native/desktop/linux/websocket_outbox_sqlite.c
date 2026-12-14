/* SPDX-License-Identifier: Apache-2.0 — Fase 484 */
#define _POSIX_C_SOURCE 200809L
#include "websocket_outbox_sqlite.h"

#include <stddef.h>
#include <string.h>
#include <sys/stat.h>

static const char *SCHEMA =
  "CREATE TABLE IF NOT EXISTS websocket_outbox ("
  " user_id TEXT NOT NULL,"
  " message_id TEXT NOT NULL,"
  " event_name TEXT NOT NULL,"
  " room_name TEXT NOT NULL,"
  " payload_json TEXT NOT NULL,"
  " created_at INTEGER NOT NULL CHECK(created_at >= 0),"
  " attempts INTEGER NOT NULL CHECK(attempts >= 0),"
  " PRIMARY KEY(user_id, message_id)"
  ");"
  "CREATE INDEX IF NOT EXISTS idx_websocket_outbox_user_created "
  "ON websocket_outbox(user_id, created_at, message_id);";

static int valid_text(const char *value) {
  if (!value || !value[0] || strlen(value) > NUSANTARA_OUTBOX_MAX_TEXT) return 0;
  if (value[0] == ' ' || value[strlen(value) - 1] == ' ') return 0;
  for (const unsigned char *p = (const unsigned char *)value; *p; ++p)
    if (*p < 0x20 || *p == 0x7f) return 0;
  return 1;
}

static int valid_record(const NusantaraOutboxRecord *r) {
  if (!r || !valid_text(r->user_id) || !valid_text(r->message_id) ||
      !valid_text(r->event_name) || !valid_text(r->room_name) ||
      !r->payload_json || !r->payload_json[0] ||
      strlen(r->payload_json) > NUSANTARA_OUTBOX_MAX_PAYLOAD ||
      r->created_at < 0 || r->attempts < 0) return 0;
  return 1;
}

NusantaraOutboxStatus nusantara_outbox_open(const char *path, sqlite3 **database) {
  if (!path || !path[0] || !database) return NUSANTARA_OUTBOX_INVALID;
  *database = NULL;
  sqlite3 *db = NULL;
  int rc = sqlite3_open_v2(path, &db,
      SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, NULL);
  if (rc != SQLITE_OK) {
    if (db) sqlite3_close(db);
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  }
  sqlite3_busy_timeout(db, 5000);
  if (sqlite3_exec(db, "PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL;"
                       "PRAGMA foreign_keys=ON;", NULL, NULL, NULL) != SQLITE_OK ||
      sqlite3_exec(db, SCHEMA, NULL, NULL, NULL) != SQLITE_OK) {
    sqlite3_close(db);
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  }
  /* Database file lives in the user's private application data directory. */
  (void)chmod(path, S_IRUSR | S_IWUSR);
  *database = db;
  return NUSANTARA_OUTBOX_OK;
}

void nusantara_outbox_close(sqlite3 *database) {
  if (database) sqlite3_close_v2(database);
}

static int jalankan(sqlite3 *db, const char *sql) {
  return sqlite3_exec(db, sql, NULL, NULL, NULL) == SQLITE_OK;
}

NusantaraOutboxStatus nusantara_outbox_save(sqlite3 *db, const NusantaraOutboxRecord *r) {
  if (!db || !valid_record(r)) return NUSANTARA_OUTBOX_INVALID;
  if (!jalankan(db, "BEGIN IMMEDIATE")) return NUSANTARA_OUTBOX_DATABASE_ERROR;

  const char *sql =
    "INSERT INTO websocket_outbox(user_id,message_id,event_name,room_name,payload_json,created_at,attempts)"
    " VALUES(?,?,?,?,?,?,?) ON CONFLICT(user_id,message_id) DO NOTHING";
  sqlite3_stmt *stmt = NULL;
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
    (void)jalankan(db, "ROLLBACK");
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  }
  sqlite3_bind_text(stmt, 1, r->user_id, -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, r->message_id, -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 3, r->event_name, -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 4, r->room_name, -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 5, r->payload_json, -1, SQLITE_TRANSIENT);
  sqlite3_bind_int64(stmt, 6, r->created_at);
  sqlite3_bind_int(stmt, 7, r->attempts);
  int rc = sqlite3_step(stmt);
  int inserted = sqlite3_changes(db);
  sqlite3_finalize(stmt);
  if (rc != SQLITE_DONE) {
    (void)jalankan(db, "ROLLBACK");
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  }
  if (inserted) {
    if (jalankan(db, "COMMIT")) return NUSANTARA_OUTBOX_OK;
    (void)jalankan(db, "ROLLBACK");
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  }

  sql = "SELECT event_name,room_name,payload_json,created_at,attempts FROM websocket_outbox "
        "WHERE user_id=? AND message_id=?";
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
    (void)jalankan(db, "ROLLBACK");
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  }
  sqlite3_bind_text(stmt, 1, r->user_id, -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, r->message_id, -1, SQLITE_TRANSIENT);
  rc = sqlite3_step(stmt);
  int same = rc == SQLITE_ROW &&
    strcmp((const char *)sqlite3_column_text(stmt, 0), r->event_name) == 0 &&
    strcmp((const char *)sqlite3_column_text(stmt, 1), r->room_name) == 0 &&
    strcmp((const char *)sqlite3_column_text(stmt, 2), r->payload_json) == 0 &&
    sqlite3_column_int64(stmt, 3) == r->created_at;
  int stored_attempts = rc == SQLITE_ROW ? sqlite3_column_int(stmt, 4) : 0;
  sqlite3_finalize(stmt);
  if (!same) {
    (void)jalankan(db, "ROLLBACK");
    return rc == SQLITE_ROW ? NUSANTARA_OUTBOX_CONFLICT : NUSANTARA_OUTBOX_DATABASE_ERROR;
  }

  if (r->attempts > stored_attempts) {
    sql = "UPDATE websocket_outbox SET attempts=? WHERE user_id=? AND message_id=?";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
      (void)jalankan(db, "ROLLBACK");
      return NUSANTARA_OUTBOX_DATABASE_ERROR;
    }
    sqlite3_bind_int(stmt, 1, r->attempts);
    sqlite3_bind_text(stmt, 2, r->user_id, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, r->message_id, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
      (void)jalankan(db, "ROLLBACK");
      return NUSANTARA_OUTBOX_DATABASE_ERROR;
    }
  }
  if (jalankan(db, "COMMIT")) return NUSANTARA_OUTBOX_OK;
  (void)jalankan(db, "ROLLBACK");
  return NUSANTARA_OUTBOX_DATABASE_ERROR;
}

NusantaraOutboxStatus nusantara_outbox_list(sqlite3 *db, const char *user_id,
                                             NusantaraOutboxVisitor visitor, void *context) {
  if (!db || !valid_text(user_id) || !visitor) return NUSANTARA_OUTBOX_INVALID;
  sqlite3_stmt *stmt = NULL;
  const char *sql = "SELECT user_id,message_id,event_name,room_name,payload_json,created_at,attempts "
                    "FROM websocket_outbox WHERE user_id=? ORDER BY created_at,message_id";
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK)
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  sqlite3_bind_text(stmt, 1, user_id, -1, SQLITE_TRANSIENT);
  int rc;
  NusantaraOutboxStatus result = NUSANTARA_OUTBOX_OK;
  while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
    NusantaraOutboxRecord record = {
      (const char *)sqlite3_column_text(stmt, 0),
      (const char *)sqlite3_column_text(stmt, 1),
      (const char *)sqlite3_column_text(stmt, 2),
      (const char *)sqlite3_column_text(stmt, 3),
      (const char *)sqlite3_column_text(stmt, 4),
      sqlite3_column_int64(stmt, 5),
      sqlite3_column_int(stmt, 6)
    };
    if (visitor(&record, context) != 0) break;
  }
  if (rc != SQLITE_DONE && rc != SQLITE_ROW) result = NUSANTARA_OUTBOX_DATABASE_ERROR;
  sqlite3_finalize(stmt);
  return result;
}

NusantaraOutboxStatus nusantara_outbox_delete(sqlite3 *db, const char *user_id,
                                               const char *message_id, int *deleted) {
  if (!db || !valid_text(user_id) || !valid_text(message_id) || !deleted)
    return NUSANTARA_OUTBOX_INVALID;
  sqlite3_stmt *stmt = NULL;
  if (sqlite3_prepare_v2(db, "DELETE FROM websocket_outbox WHERE user_id=? AND message_id=?",
                         -1, &stmt, NULL) != SQLITE_OK)
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  sqlite3_bind_text(stmt, 1, user_id, -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, message_id, -1, SQLITE_TRANSIENT);
  int rc = sqlite3_step(stmt);
  *deleted = sqlite3_changes(db);
  sqlite3_finalize(stmt);
  return rc == SQLITE_DONE ? NUSANTARA_OUTBOX_OK : NUSANTARA_OUTBOX_DATABASE_ERROR;
}

NusantaraOutboxStatus nusantara_outbox_count(sqlite3 *db, const char *user_id, int *count) {
  if (!db || !valid_text(user_id) || !count) return NUSANTARA_OUTBOX_INVALID;
  sqlite3_stmt *stmt = NULL;
  if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM websocket_outbox WHERE user_id=?",
                         -1, &stmt, NULL) != SQLITE_OK)
    return NUSANTARA_OUTBOX_DATABASE_ERROR;
  sqlite3_bind_text(stmt, 1, user_id, -1, SQLITE_TRANSIENT);
  int rc = sqlite3_step(stmt);
  if (rc == SQLITE_ROW) *count = sqlite3_column_int(stmt, 0);
  sqlite3_finalize(stmt);
  return rc == SQLITE_ROW ? NUSANTARA_OUTBOX_OK : NUSANTARA_OUTBOX_DATABASE_ERROR;
}
