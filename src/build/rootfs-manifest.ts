/**
 * Phase 633 — deterministic rootfs manifest generation and verification.
 *
 * The staging tree is required to be immutable while this operation runs.
 * Symlinks and special files are rejected; regular files are opened with
 * O_NOFOLLOW where the host supports it and checked against lstat/fstat.
 */
import { constants } from 'node:fs';
import { lstat, open, readdir, realpath } from 'node:fs/promises';
import { createHash, verify as verifySignature } from 'node:crypto';
import path from 'node:path';

export type RootfsEntryKind = 'file' | 'directory';
export interface RootfsManifestEntry {
  readonly path: string;
  readonly kind: RootfsEntryKind;
  readonly size: number;
  readonly mode: 0o644 | 0o755;
  readonly sha256: string | null;
}
export interface RootfsManifest {
  readonly formatVersion: 1;
  readonly rootfsVersion: string;
  readonly entries: readonly RootfsManifestEntry[];
}

const MAX_ENTRIES = 100_000;
const MAX_FILE_BYTES = 16n * 1024n * 1024n * 1024n;
const SEMVER = /^[vV]?\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?$/u;

function compareText(a: string, b: string): number {
  return a < b ? -1 : a > b ? 1 : 0;
}
function validateRelativePath(value: string): void {
  if (!value || value.startsWith('/') || value.includes('\\') ||
      value.includes('\0') || value !== value.normalize('NFC') ||
      /[\u0000-\u001f\u007f]/u.test(value) ||
      value.split('/').some(part => !part || part === '.' || part === '..')) {
    throw new Error(`Jalur rootfs tidak aman: ${JSON.stringify(value)}`);
  }
}
function withinRoot(root: string, candidate: string): boolean {
  const relative = path.relative(root, candidate);
  return relative === '' || (!relative.startsWith('..' + path.sep) &&
    relative !== '..' && !path.isAbsolute(relative));
}
function sameIdentity(a: Awaited<ReturnType<typeof lstat>>,
                      b: Awaited<ReturnType<typeof lstat>>): boolean {
  return a.dev === b.dev && a.ino === b.ino && a.size === b.size &&
    a.mtimeMs === b.mtimeMs && a.mode === b.mode;
}
async function assertContained(root: string, candidate: string): Promise<void> {
  const resolved = await realpath(candidate);
  if (!withinRoot(root, resolved)) throw new Error(`Jalur keluar dari rootfs: ${candidate}`);
}
async function hashRegularFile(root: string, filePath: string): Promise<{size: number; sha256: string; mode: 0o644 | 0o755}> {
  const before = await lstat(filePath, { bigint: true });
  if (before.isSymbolicLink()) throw new Error(`Symlink tidak diizinkan: ${filePath}`);
  if (!before.isFile()) throw new Error(`Bukan berkas reguler: ${filePath}`);
  if ((before.mode & 0o7000n) !== 0n) throw new Error(`Mode setuid/setgid/sticky ditolak: ${filePath}`);
  if (before.nlink !== 1n) throw new Error(`Hard link ditolak: ${filePath}`);
  if (before.size > MAX_FILE_BYTES) throw new Error(`Berkas terlalu besar: ${filePath}`);
  await assertContained(root, filePath);
  const noFollow = constants.O_NOFOLLOW ?? 0;
  const handle = await open(filePath, constants.O_RDONLY | noFollow);
  try {
    const opened = await handle.stat({ bigint: true });
    if (!opened.isFile() || opened.dev !== before.dev || opened.ino !== before.ino ||
        opened.size !== before.size || opened.mtimeNs !== before.mtimeNs) {
      throw new Error(`Berkas berubah saat dibuka: ${filePath}`);
    }
    const hash = createHash('sha256');
    const chunk = Buffer.allocUnsafe(1024 * 1024);
    let position = 0n;
    while (position < opened.size) {
      const remaining = opened.size - position;
      const length = Number(remaining > BigInt(chunk.length) ? BigInt(chunk.length) : remaining);
      const { bytesRead } = await handle.read(chunk, 0, length, Number(position));
      if (bytesRead <= 0) throw new Error(`Pembacaan terpotong: ${filePath}`);
      hash.update(chunk.subarray(0, bytesRead));
      position += BigInt(bytesRead);
    }
    const after = await handle.stat({ bigint: true });
    if (after.dev !== opened.dev || after.ino !== opened.ino ||
        after.size !== opened.size || after.mtimeNs !== opened.mtimeNs) {
      throw new Error(`Berkas berubah saat dihitung checksum: ${filePath}`);
    }
    return {
      size: Number(opened.size),
      sha256: hash.digest('hex'),
      mode: (opened.mode & 0o111n) !== 0n ? 0o755 : 0o644,
    };
  } finally {
    await handle.close();
  }
}

export async function createRootfsManifest(rootDirectory: string, rootfsVersion: string): Promise<RootfsManifest> {
  if (typeof rootfsVersion !== 'string' || !SEMVER.test(rootfsVersion)) {
    throw new TypeError('Versi rootfs harus mengikuti SemVer.');
  }
  const rootInput = path.resolve(rootDirectory);
  const rootStat = await lstat(rootInput, { bigint: true });
  if (rootStat.isSymbolicLink() || !rootStat.isDirectory()) {
    throw new Error('Root staging harus berupa direktori nyata, bukan symlink.');
  }
  const root = await realpath(rootInput);
  const entries: RootfsManifestEntry[] = [];
  const exactPaths = new Set<string>();
  const foldedPaths = new Set<string>();

  const addPath = (relative: string): void => {
    validateRelativePath(relative);
    const folded = relative.toLowerCase();
    if (exactPaths.has(relative) || foldedPaths.has(folded)) {
      throw new Error(`Jalur duplikat atau bentrok huruf besar/kecil: ${relative}`);
    }
    exactPaths.add(relative);
    foldedPaths.add(folded);
    if (entries.length >= MAX_ENTRIES) throw new Error('Jumlah entri rootfs melampaui batas.');
  };

  const walk = async (directory: string): Promise<void> => {
    await assertContained(root, directory);
    const children = await readdir(directory, { withFileTypes: true });
    children.sort((a, b) => compareText(a.name, b.name));
    for (const child of children) {
      const absolute = path.join(directory, child.name);
      const relativeNative = path.relative(root, absolute);
      const relative = relativeNative.split(path.sep).join('/');
      validateRelativePath(relative);
      const stat = await lstat(absolute, { bigint: true });
      if (stat.isSymbolicLink()) throw new Error(`Symlink ditolak oleh kebijakan rootfs: ${relative}`);
      await assertContained(root, absolute);
      if (stat.isDirectory()) {
        addPath(relative);
        entries.push(Object.freeze({ path: relative, kind: 'directory', size: 0, mode: 0o755, sha256: null }));
        await walk(absolute);
      } else if (stat.isFile()) {
        addPath(relative);
        const file = await hashRegularFile(root, absolute);
        entries.push(Object.freeze({ path: relative, kind: 'file', ...file }));
      } else {
        throw new Error(`Jenis filesystem khusus ditolak: ${relative}`);
      }
    }
  };

  await walk(root);
  entries.sort((a, b) => compareText(a.path, b.path));
  return Object.freeze({
    formatVersion: 1,
    rootfsVersion,
    entries: Object.freeze(entries),
  });
}

export function serializeRootfsManifest(manifest: RootfsManifest): string {
  if (!manifest || manifest.formatVersion !== 1 ||
      typeof manifest.rootfsVersion !== 'string' || !SEMVER.test(manifest.rootfsVersion) ||
      !Array.isArray(manifest.entries) || manifest.entries.length > MAX_ENTRIES) {
    throw new TypeError('Manifest rootfs tidak valid.');
  }
  const entries = [...manifest.entries].map(entry => {
    validateRelativePath(entry.path);
    if (entry.kind === 'directory') {
      if (entry.size !== 0 || entry.mode !== 0o755 || entry.sha256 !== null) {
        throw new TypeError(`Metadata direktori tidak valid: ${entry.path}`);
      }
    } else if (entry.kind === 'file') {
      if (!Number.isSafeInteger(entry.size) || entry.size < 0 ||
          (entry.mode !== 0o644 && entry.mode !== 0o755) ||
          typeof entry.sha256 !== 'string' || !/^[0-9a-f]{64}$/u.test(entry.sha256)) {
        throw new TypeError(`Metadata berkas tidak valid: ${entry.path}`);
      }
    } else {
      throw new TypeError(`Jenis entri tidak didukung: ${entry.path}`);
    }
    return { path: entry.path, kind: entry.kind, size: entry.size, mode: entry.mode, sha256: entry.sha256 };
  }).sort((a, b) => compareText(a.path, b.path));
  for (let i = 1; i < entries.length; i++) {
    if (entries[i - 1].path.toLowerCase() === entries[i].path.toLowerCase()) {
      throw new TypeError(`Jalur manifest bentrok: ${entries[i].path}`);
    }
  }
  return JSON.stringify({ formatVersion: 1, rootfsVersion: manifest.rootfsVersion, entries });
}

export async function verifyRootfsManifest(rootDirectory: string, manifest: RootfsManifest): Promise<boolean> {
  try {
    const expected = await createRootfsManifest(rootDirectory, manifest.rootfsVersion);
    return serializeRootfsManifest(expected) === serializeRootfsManifest(manifest);
  } catch {
    return false;
  }
}

export function verifyRootfsManifestSignature(
  manifest: RootfsManifest, signature: Uint8Array, publicKeyPem: string,
): boolean {
  try {
    if (!(signature instanceof Uint8Array) || !publicKeyPem.trim()) return false;
    return verifySignature(null, Buffer.from(serializeRootfsManifest(manifest), 'utf8'),
      publicKeyPem, Buffer.from(signature));
  } catch {
    return false;
  }
}
