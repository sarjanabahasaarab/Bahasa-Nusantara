/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Parser perintah inti NUSANTARA OS.
 * Bahasa Indonesia adalah nama perintah kanonis; alias asing hanya untuk kompatibilitas.
 * Modul ini TIDAK mengeksekusi perintah atau memanggil shell host.
 */

export type ShellCommandId =
  | 'bantuan'
  | 'info-sistem'
  | 'status'
  | 'daftar-berkas'
  | 'masuk'
  | 'lokasi'
  | 'buat-folder'
  | 'hapus-berkas'
  | 'salin'
  | 'pindah'
  | 'cari'
  | 'daftar-proses'
  | 'info-memori'
  | 'info-jaringan'
  | 'bersihkan'
  | 'matikan'
  | 'mulai-ulang';

export type ShellConfirmation = 'tidak' | 'wajib';

export interface ShellCommandDefinition {
  readonly id: ShellCommandId;
  readonly nama: string;
  readonly aliases: readonly string[];
  readonly minArgs: number;
  readonly maxArgs: number;
  readonly confirmation: ShellConfirmation;
  readonly description: string;
}

export type ShellParseErrorCode =
  | 'INPUT_KOSONG'
  | 'INPUT_TERLALU_PANJANG'
  | 'KARAKTER_KENDALI'
  | 'KUTIP_TIDAK_BERPASANGAN'
  | 'ESCAPE_TIDAK_SAH'
  | 'OPERATOR_TIDAK_DIDUKUNG'
  | 'PERINTAH_TIDAK_DIKENAL'
  | 'JUMLAH_ARGUMEN_TIDAK_SAH';

export interface ShellParseError {
  readonly ok: false;
  readonly code: ShellParseErrorCode;
  readonly message: string;
}

export interface ParsedShellCommand {
  readonly ok: true;
  readonly command: ShellCommandDefinition;
  readonly args: readonly string[];
  readonly perluKonfirmasi: boolean;
}

export type ShellParseResult = ParsedShellCommand | ShellParseError;

export const BATAS_PANJANG_PERINTAH = 4096;

const DEFINITIONS: readonly ShellCommandDefinition[] = Object.freeze([
  { id: 'bantuan', nama: 'bantuan', aliases: ['help'], minArgs: 0, maxArgs: 1, confirmation: 'tidak', description: 'Menampilkan bantuan perintah.' },
  { id: 'info-sistem', nama: 'info sistem', aliases: ['system-info'], minArgs: 0, maxArgs: 0, confirmation: 'tidak', description: 'Menampilkan informasi sistem operasi.' },
  { id: 'status', nama: 'status', aliases: ['status'], minArgs: 0, maxArgs: 0, confirmation: 'tidak', description: 'Menampilkan status sistem.' },
  { id: 'daftar-berkas', nama: 'daftar berkas', aliases: ['ls', 'dir', 'list files'], minArgs: 0, maxArgs: 1, confirmation: 'tidak', description: 'Menampilkan isi direktori.' },
  { id: 'masuk', nama: 'masuk', aliases: ['cd', 'change directory'], minArgs: 1, maxArgs: 1, confirmation: 'tidak', description: 'Berpindah direktori kerja.' },
  { id: 'lokasi', nama: 'lokasi', aliases: ['pwd', 'where am i'], minArgs: 0, maxArgs: 0, confirmation: 'tidak', description: 'Menampilkan direktori kerja saat ini.' },
  { id: 'buat-folder', nama: 'buat folder', aliases: ['mkdir', 'make directory'], minArgs: 1, maxArgs: 1, confirmation: 'tidak', description: 'Membuat direktori baru.' },
  { id: 'hapus-berkas', nama: 'hapus berkas', aliases: ['rm', 'del', 'delete file'], minArgs: 1, maxArgs: 1, confirmation: 'wajib', description: 'Menghapus berkas setelah izin dan konfirmasi.' },
  { id: 'salin', nama: 'salin', aliases: ['cp', 'copy'], minArgs: 2, maxArgs: 2, confirmation: 'tidak', description: 'Menyalin berkas.' },
  { id: 'pindah', nama: 'pindah', aliases: ['mv', 'move'], minArgs: 2, maxArgs: 2, confirmation: 'wajib', description: 'Memindahkan atau mengganti nama berkas.' },
  { id: 'cari', nama: 'cari', aliases: ['find', 'search'], minArgs: 1, maxArgs: 2, confirmation: 'tidak', description: 'Mencari berkas atau direktori.' },
  { id: 'daftar-proses', nama: 'daftar proses', aliases: ['ps', 'list processes'], minArgs: 0, maxArgs: 0, confirmation: 'tidak', description: 'Menampilkan proses yang berjalan.' },
  { id: 'info-memori', nama: 'info memori', aliases: ['memory-info', 'free'], minArgs: 0, maxArgs: 0, confirmation: 'tidak', description: 'Menampilkan informasi penggunaan memori.' },
  { id: 'info-jaringan', nama: 'info jaringan', aliases: ['network-info', 'ip'], minArgs: 0, maxArgs: 0, confirmation: 'tidak', description: 'Menampilkan informasi jaringan.' },
  { id: 'bersihkan', nama: 'bersihkan', aliases: ['clear', 'cls'], minArgs: 0, maxArgs: 0, confirmation: 'tidak', description: 'Membersihkan tampilan terminal.' },
  { id: 'matikan', nama: 'matikan', aliases: ['shutdown', 'poweroff'], minArgs: 0, maxArgs: 0, confirmation: 'wajib', description: 'Mematikan sistem setelah izin dan konfirmasi.' },
  { id: 'mulai-ulang', nama: 'mulai ulang', aliases: ['reboot', 'restart'], minArgs: 0, maxArgs: 0, confirmation: 'wajib', description: 'Memulai ulang sistem setelah izin dan konfirmasi.' },
].map((item) => Object.freeze({ ...item, aliases: Object.freeze([...item.aliases]) }) as ShellCommandDefinition));

const BY_NAME = new Map<string, ShellCommandDefinition>();
for (const definition of DEFINITIONS) {
  BY_NAME.set(definition.nama, definition);
  for (const alias of definition.aliases) BY_NAME.set(alias, definition);
}

export function daftarPerintahShell(): readonly ShellCommandDefinition[] {
  return DEFINITIONS;
}

function gagal(code: ShellParseErrorCode, message: string): ShellParseError {
  return Object.freeze({ ok: false, code, message });
}

function tokenisasi(input: string): { tokens?: string[]; error?: ShellParseError } {
  const tokens: string[] = [];
  let current = '';
  let quote: "'" | '"' | null = null;
  let escaped = false;
  let tokenStarted = false;

  for (let index = 0; index < input.length; index += 1) {
    const char = input[index];

    if (char === '\\' && quote !== "'") {
      if (escaped) {
        current += char;
        escaped = false;
        tokenStarted = true;
        continue;
      }
      escaped = true;
      tokenStarted = true;
      continue;
    }

    if (escaped) {
      if (char !== '"' && char !== '\\' && char !== ' ') {
        return { error: gagal('ESCAPE_TIDAK_SAH', 'Urutan escape tidak didukung.') };
      }
      current += char;
      escaped = false;
      tokenStarted = true;
      continue;
    }

    if (quote !== null) {
      if (char === quote) quote = null;
      else current += char;
      tokenStarted = true;
      continue;
    }

    if (char === "'" || char === '"') {
      quote = char;
      tokenStarted = true;
      continue;
    }

    if (char === ' ' || char === '\t') {
      if (tokenStarted) {
        tokens.push(current);
        current = '';
        tokenStarted = false;
      }
      continue;
    }

    if ('|;&<>'.includes(char)) {
      return { error: gagal('OPERATOR_TIDAK_DIDUKUNG', 'Operator shell, pengalihan, dan rangkaian perintah belum didukung.') };
    }

    current += char;
    tokenStarted = true;
  }

  if (escaped) return { error: gagal('ESCAPE_TIDAK_SAH', 'Karakter escape tidak lengkap.') };
  if (quote !== null) return { error: gagal('KUTIP_TIDAK_BERPASANGAN', 'Tanda kutip belum ditutup.') };
  if (tokenStarted) tokens.push(current);
  return { tokens };
}

/**
 * Mengurai satu perintah NUSANTARA tanpa mengeksekusinya.
 * Tidak memakai eval, proses shell host, ekspansi variabel, pipeline, atau substitusi perintah.
 */
export interface ShellParserOptions {\n  /** Aktifkan alias asing hanya untuk migrasi atau kompatibilitas eksplisit. */\n  readonly izinkanAliasKompatibilitas?: boolean;\n}\n\nexport function uraikanPerintahShell(input: string, options: ShellParserOptions = {}): ShellParseResult {
  if (typeof input !== 'string' || input.trim().length === 0) {
    return gagal('INPUT_KOSONG', 'Masukkan perintah. Ketik "bantuan" untuk melihat daftar perintah.');
  }
  if (input.length > BATAS_PANJANG_PERINTAH) {
    return gagal('INPUT_TERLALU_PANJANG', 'Perintah melebihi batas 4096 karakter.');
  }
  if (/[\u0000-\u001F\u007F]/u.test(input)) {
    return gagal('KARAKTER_KENDALI', 'Perintah mengandung karakter kendali yang tidak diizinkan.');
  }

  const parsed = tokenisasi(input.trim());
  if (parsed.error) return parsed.error;
  const tokens = parsed.tokens ?? [];
  if (tokens.length === 0) return gagal('INPUT_KOSONG', 'Masukkan perintah.');

  let command: ShellCommandDefinition | undefined;
  let consumed = 0;
  const namaPerintah = options.izinkanAliasKompatibilitas\n    ? BY_NAME\n    : new Map(DEFINITIONS.map((definition) => [definition.nama, definition]));\n  for (const [phrase, definition] of namaPerintah) {
    const parts = phrase.split(' ');
    if (parts.length <= consumed || parts.length > tokens.length) continue;
    const matches = parts.every((part, index) =>
      tokens[index].toLocaleLowerCase('id-ID') === part
    );
    if (matches) {
      command = definition;
      consumed = parts.length;
    }
  }
  if (!command) {
    return gagal('PERINTAH_TIDAK_DIKENAL', 'Perintah tidak dikenal. Ketik "bantuan" untuk melihat daftar perintah.');
  }
  const args = tokens.slice(consumed);
  if (args.length < command.minArgs || args.length > command.maxArgs) {
    return gagal(
      'JUMLAH_ARGUMEN_TIDAK_SAH',
      `Perintah "${command.nama}" memerlukan ${command.minArgs === command.maxArgs ? command.minArgs : `${command.minArgs} sampai ${command.maxArgs}`} argumen.`,
    );
  }

  return Object.freeze({
    ok: true,
    command,
    args: Object.freeze(args),
    perluKonfirmasi: command.confirmation === 'wajib',
  });
}
