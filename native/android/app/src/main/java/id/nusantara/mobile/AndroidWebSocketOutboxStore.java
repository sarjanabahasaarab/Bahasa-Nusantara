package id.nusantara.mobile;

import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.database.sqlite.SQLiteOpenHelper;

import org.json.JSONException;
import org.json.JSONTokener;

import java.util.ArrayList;
import java.util.List;

/**
 * Fase 483 — penyimpanan outbox WebSocket Android berbasis SQLite privat aplikasi.
 * Data payload disimpan sebagai JSON; token/kredensial tidak boleh dimasukkan ke payload.
 */
public final class AndroidWebSocketOutboxStore extends SQLiteOpenHelper {
    private static final String DATABASE_NAME = "nusantara_realtime_outbox.db";
    private static final int DATABASE_VERSION = 1;
    private static final String TABLE = "websocket_outbox";
    private static final int MAX_TEXT_LENGTH = 512;
    private static final int MAX_JSON_BYTES = 1024 * 1024;

    public static final class Record {
        public final String userId;
        public final String messageId;
        public final String eventName;
        public final String roomName;
        public final String payloadJson;
        public final long createdAt;
        public final int attempts;

        Record(String userId, String messageId, String eventName, String roomName,
               String payloadJson, long createdAt, int attempts) {
            this.userId = userId;
            this.messageId = messageId;
            this.eventName = eventName;
            this.roomName = roomName;
            this.payloadJson = payloadJson;
            this.createdAt = createdAt;
            this.attempts = attempts;
        }
    }

    public AndroidWebSocketOutboxStore(Context context) {
        super(context.getApplicationContext(), DATABASE_NAME, null, DATABASE_VERSION);
        setWriteAheadLoggingEnabled(true);
    }

    @Override public void onCreate(SQLiteDatabase db) {
        db.execSQL("CREATE TABLE " + TABLE + " (" +
            "user_id TEXT NOT NULL, message_id TEXT NOT NULL, event_name TEXT NOT NULL, " +
            "room_name TEXT NOT NULL, payload_json TEXT NOT NULL, created_at INTEGER NOT NULL, " +
            "attempts INTEGER NOT NULL CHECK(attempts >= 0), " +
            "PRIMARY KEY(user_id, message_id))");
        db.execSQL("CREATE INDEX idx_websocket_outbox_user_created " +
            "ON " + TABLE + "(user_id, created_at, message_id)");
    }

    @Override public void onUpgrade(SQLiteDatabase db, int oldVersion, int newVersion) {
        // Skema v1 belum memiliki migrasi; setiap versi berikutnya wajib menambah migrasi eksplisit.
    }

    public synchronized void simpan(Record record) {
        validasi(record);
        SQLiteDatabase db = getWritableDatabase();
        ContentValues values = new ContentValues();
        values.put("user_id", record.userId);
        values.put("message_id", record.messageId);
        values.put("event_name", record.eventName);
        values.put("room_name", record.roomName);
        values.put("payload_json", record.payloadJson);
        values.put("created_at", record.createdAt);
        values.put("attempts", record.attempts);
        db.beginTransaction();
        try {
            // ID pesan bersifat idempoten: pengulangan konten yang sama adalah no-op,
            // sedangkan pemakaian ulang ID untuk konten berbeda harus ditolak.
            try (Cursor cursor = db.query(TABLE,
                    new String[]{"event_name", "room_name", "payload_json", "created_at", "attempts"},
                    "user_id = ? AND message_id = ?",
                    new String[]{record.userId, record.messageId}, null, null, null)) {
                if (cursor.moveToFirst()) {
                    boolean sama = kontenSama(
                        record,
                        cursor.getString(0),
                        cursor.getString(1),
                        cursor.getString(2),
                        cursor.getLong(3));
                    if (!sama) {
                        throw new IllegalStateException(
                            "ID pesan outbox sudah digunakan untuk konten yang berbeda.");
                    }
                    int attemptsTerkini = attemptsMonoton(record.attempts, cursor.getInt(4));
                    if (attemptsTerkini != cursor.getInt(4)) {
                        ContentValues metadata = new ContentValues();
                        metadata.put("attempts", attemptsTerkini);
                        db.update(TABLE, metadata, "user_id = ? AND message_id = ?",
                            new String[]{record.userId, record.messageId});
                    }
                    db.setTransactionSuccessful();
                    return;
                }
            }
            db.insertOrThrow(TABLE, null, values);
            db.setTransactionSuccessful();
        } finally {
            db.endTransaction();
        }
    }

    static int attemptsMonoton(int masuk, int tersimpan) {
        return Math.max(masuk, tersimpan);
    }

    static boolean kontenSama(Record record, String eventName, String roomName,
                              String payloadJson, long createdAt) {
        return record != null
            && record.eventName.equals(eventName)
            && record.roomName.equals(roomName)
            && record.payloadJson.equals(payloadJson)
            && record.createdAt == createdAt;
    }

    public synchronized List<Record> daftar(String userId) {
        validasiTeks(userId, "Identitas pengguna");
        List<Record> records = new ArrayList<>();
        SQLiteDatabase db = getReadableDatabase();
        try (Cursor cursor = db.query(TABLE,
                new String[]{"user_id", "message_id", "event_name", "room_name",
                    "payload_json", "created_at", "attempts"},
                "user_id = ?", new String[]{userId}, null, null,
                "created_at ASC, message_id ASC")) {
            while (cursor.moveToNext()) {
                records.add(new Record(cursor.getString(0), cursor.getString(1),
                    cursor.getString(2), cursor.getString(3), cursor.getString(4),
                    cursor.getLong(5), cursor.getInt(6)));
            }
        }
        return records;
    }

    public synchronized boolean hapus(String userId, String messageId) {
        validasiTeks(userId, "Identitas pengguna");
        validasiTeks(messageId, "ID pesan");
        SQLiteDatabase db = getWritableDatabase();
        return db.delete(TABLE, "user_id = ? AND message_id = ?",
            new String[]{userId, messageId}) == 1;
    }

    public synchronized int jumlah(String userId) {
        validasiTeks(userId, "Identitas pengguna");
        try (Cursor cursor = getReadableDatabase().rawQuery(
                "SELECT COUNT(*) FROM " + TABLE + " WHERE user_id = ?",
                new String[]{userId})) {
            return cursor.moveToFirst() ? cursor.getInt(0) : 0;
        }
    }

    static void validasi(Record record) {
        if (record == null) throw new IllegalArgumentException("Record outbox wajib diisi.");
        validasiTeks(record.userId, "Identitas pengguna");
        validasiTeks(record.messageId, "ID pesan");
        validasiTeks(record.eventName, "Nama acara");
        validasiTeks(record.roomName, "Nama ruang");
        if (record.payloadJson == null ||
            record.payloadJson.getBytes(java.nio.charset.StandardCharsets.UTF_8).length > MAX_JSON_BYTES) {
            throw new IllegalArgumentException("Payload JSON outbox tidak valid atau terlalu besar.");
        }
        try {
            new JSONTokener(record.payloadJson).nextValue();
        } catch (JSONException error) {
            throw new IllegalArgumentException("Payload outbox harus berupa JSON valid.", error);
        }
        if (record.createdAt < 0 || record.attempts < 0) {
            throw new IllegalArgumentException("Waktu atau jumlah percobaan outbox tidak valid.");
        }
    }

    private static void validasiTeks(String value, String label) {
        if (value == null || value.trim().isEmpty() || !value.equals(value.trim()) ||
            value.length() > MAX_TEXT_LENGTH || value.matches(".*[\\x00-\\x1f\\x7f].*")) {
            throw new IllegalArgumentException(label + " outbox tidak valid.");
        }
    }
}
