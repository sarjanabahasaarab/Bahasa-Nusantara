/**
 * RamFS - Implementasi In-Memory Filesystem untuk Kernel Nusantara.
 */

import {
  DirectoryEntry,
  FileMetadata,
  FileType,
  IFileSystem,
} from './types.js';

interface RamFSNode {
  inode: number;
  name: string;
  type: FileType;
  permissions: number;
  createdAt: number;
  modifiedAt: number;
  data: Uint8Array; // data untuk regular file
  children: Map<string, RamFSNode>; // untuk directory
}

export class RamFS implements IFileSystem {
  readonly name = 'ramfs';
  readonly rootPath: string;
  /** Batas ukuran satu berkas untuk mencegah alokasi sparse yang tidak terkendali. */
  readonly maxFileSizeBytes: number;

  private mounted = false;
  private nextInode = 1;
  private root: RamFSNode;

  constructor(rootPath = '/', maxFileSizeBytes = 64 * 1024 * 1024) {
    if (!Number.isSafeInteger(maxFileSizeBytes) || maxFileSizeBytes < 1 || maxFileSizeBytes > 1024 * 1024 * 1024) {
      throw new RangeError('Batas ukuran berkas RamFS harus berupa bilangan bulat aman antara 1 byte dan 1 GiB.');
    }
    this.rootPath = this.normalizePath(rootPath);
    this.maxFileSizeBytes = maxFileSizeBytes;
    this.root = {
      inode: this.nextInode++,
      name: '',
      type: 'directory',
      permissions: 0o755,
      createdAt: Date.now(),
      modifiedAt: Date.now(),
      data: new Uint8Array(0),
      children: new Map(),
    };
  }

  mount(): boolean {
    this.mounted = true;
    return true;
  }

  unmount(): boolean {
    this.mounted = false;
    return true;
  }

  isMounted(): boolean {
    return this.mounted;
  }

  /**
   * Batas nama mengikuti praktik filesystem umum: total jalur 4096 byte
   * dan setiap komponen 255 byte. NUL/control character ditolak agar
   * jalur tidak ambigu saat diteruskan ke backend native.
   */
  private validPath(path: unknown): path is string {
    if (typeof path !== 'string' || path.length === 0) return false;
    if (/[\u0000-\u001F\u007F]/u.test(path)) return false;
    const encoder = new TextEncoder();
    if (encoder.encode(path).byteLength > 4096) return false;
    for (const segment of path.split('/')) {
      if (segment === '' || segment === '.' || segment === '..') continue;
      if (encoder.encode(segment).byteLength > 255) return false;
    }
    return true;
  }

  private normalizePath(p: string): string {
    const segments = p.split('/').filter((s) => s.length > 0 && s !== '.');
    const resolved: string[] = [];
    for (const seg of segments) {
      if (seg === '..') {
        if (resolved.length > 0) resolved.pop();
      } else {
        resolved.push(seg);
      }
    }
    return '/' + resolved.join('/');
  }

  private findNode(path: string): RamFSNode | null {
    const norm = this.normalizePath(path);
    if (norm === '/' || norm === '') return this.root;

    const parts = norm.split('/').filter(Boolean);
    let curr = this.root;

    for (const part of parts) {
      if (curr.type !== 'directory') return null;
      const child = curr.children.get(part);
      if (!child) return null;
      curr = child;
    }
    return curr;
  }

  private findParentNode(path: string): { parent: RamFSNode; basename: string } | null {
    const norm = this.normalizePath(path);
    if (norm === '/' || norm === '') return null;

    const parts = norm.split('/').filter(Boolean);
    const basename = parts.pop()!;
    let curr = this.root;

    for (const part of parts) {
      if (curr.type !== 'directory') return null;
      const child = curr.children.get(part);
      if (!child) return null;
      curr = child;
    }
    return { parent: curr, basename };
  }

  lookup(path: string): FileMetadata | null {
    if (!this.validPath(path)) return null;
    const node = this.findNode(path);
    if (!node) return null;
    return {
      inode: node.inode,
      name: node.name,
      type: node.type,
      size: node.type === 'directory' ? node.children.size : node.data.byteLength,
      permissions: node.permissions,
      createdAt: node.createdAt,
      modifiedAt: node.modifiedAt,
    };
  }

  stat(path: string): FileMetadata | null {
    return this.lookup(path);
  }

  create(path: string, type: FileType, permissions = 0o644): boolean {
    if (!this.validPath(path)) return false;
    if (type !== 'regular' && type !== 'directory' && type !== 'character_device') return false;
    // Simpan hanya bit izin yang dikenal; tolak NaN, pecahan, nilai negatif,
    // dan bit di luar mode Unix yang didukung.
    if (!Number.isSafeInteger(permissions) || permissions < 0 || permissions > 0o7777) return false;
    const loc = this.findParentNode(path);
    if (!loc) return false;
    if (loc.parent.type !== 'directory') return false;
    if (loc.parent.children.has(loc.basename)) return false; // Berkas sudah ada

    const now = Date.now();
    const node: RamFSNode = {
      inode: this.nextInode++,
      name: loc.basename,
      type,
      permissions,
      createdAt: now,
      modifiedAt: now,
      data: new Uint8Array(0),
      children: new Map(),
    };
    loc.parent.children.set(loc.basename, node);
    loc.parent.modifiedAt = now;
    return true;
  }

  read(path: string, offset: number, length: number): Uint8Array | null {
    if (!this.validPath(path)) return null;
    // Offset/length berasal dari syscall atau lapisan VFS: tolak nilai negatif,
    // pecahan, tak hingga, dan overflow sebelum menyentuh TypedArray.
    if (!Number.isSafeInteger(offset) || offset < 0) return null;
    if (!Number.isSafeInteger(length) || length < 0) return null;
    if (!Number.isSafeInteger(offset + length)) return null;

    const node = this.findNode(path);
    if (!node || node.type !== 'regular') return null;

    if (length === 0 || offset >= node.data.byteLength) {
      return new Uint8Array(0);
    }
    const end = Math.min(node.data.byteLength, offset + length);
    return node.data.slice(offset, end);
  }

  write(path: string, offset: number, data: Uint8Array): number {
    if (!this.validPath(path)) return -1;
    if (!Number.isSafeInteger(offset) || offset < 0) return -1;
    if (!(data instanceof Uint8Array)) return -1;
    const reqSize = offset + data.byteLength;
    if (!Number.isSafeInteger(reqSize) || reqSize > this.maxFileSizeBytes) return -1;
    // Penulisan kosong tidak boleh membuat sparse file raksasa atau mengubah mtime.
    if (data.byteLength === 0) return 0;

    let node = this.findNode(path);
    if (!node) {
      // Buat berkas baru secara otomatis
      if (!this.create(path, 'regular')) return -1;
      node = this.findNode(path);
      if (!node) return -1;
    }

    if (node.type !== 'regular') return -1;

    if (reqSize > node.data.byteLength) {
      let newData: Uint8Array;
      try {
        newData = new Uint8Array(reqSize);
      } catch {
        // Gagal alokasi tidak boleh mengubah isi berkas yang sudah ada.
        return -1;
      }
      newData.set(node.data, 0);
      node.data = newData;
    }

    node.data.set(data, offset);
    node.modifiedAt = Date.now();
    return data.byteLength;
  }

  /** Kosongkan isi berkas reguler tanpa mengganti inode atau metadata pembuatannya. */
  truncate(path: string): boolean {
    if (!this.validPath(path)) return false;
    const node = this.findNode(path);
    if (!node || node.type !== 'regular') return false;
    node.data = new Uint8Array(0);
    node.modifiedAt = Date.now();
    return true;
  }

  /** Rename atomik pada struktur Map RamFS; tidak menimpa entri yang telah ada. */
  rename(sourcePath: string, destinationPath: string): boolean {
    if (!this.validPath(sourcePath) || !this.validPath(destinationPath)) return false;
    const source = this.findParentNode(sourcePath);
    const destination = this.findParentNode(destinationPath);
    if (!source || !destination) return false;
    if (source.parent.type !== 'directory' || destination.parent.type !== 'directory') return false;
    const node = source.parent.children.get(source.basename);
    if (!node || destination.parent.children.has(destination.basename)) return false;
    if (node.type === 'directory') {
      const sourceNormalized = this.normalizePath(sourcePath);
      const destinationNormalized = this.normalizePath(destinationPath);
      if (destinationNormalized.startsWith(sourceNormalized + '/')) return false;
    }
    // Tidak ada operasi await/callback di antara delete dan set: perubahan bersifat atomik
    // terhadap pemanggil JavaScript pada runtime tunggal ini.
    source.parent.children.delete(source.basename);
    node.name = destination.basename;
    node.modifiedAt = Date.now();
    destination.parent.children.set(destination.basename, node);
    const now = Date.now();
    source.parent.modifiedAt = now;
    destination.parent.modifiedAt = now;
    return true;
  }

  remove(path: string): boolean {
    if (!this.validPath(path)) return false;
    const loc = this.findParentNode(path);
    if (!loc) return false;
    const target = loc.parent.children.get(loc.basename);
    if (!target) return false;

    // Jika direktori, pastikan kosong
    if (target.type === 'directory' && target.children.size > 0) {
      return false;
    }

    loc.parent.children.delete(loc.basename);
    loc.parent.modifiedAt = Date.now();
    return true;
  }

  readdir(path: string): DirectoryEntry[] | null {
    if (!this.validPath(path)) return null;
    const node = this.findNode(path);
    if (!node || node.type !== 'directory') return null;

    const entries: DirectoryEntry[] = [];
    for (const child of node.children.values()) {
      entries.push({
        name: child.name,
        inode: child.inode,
        type: child.type,
        size: child.type === 'directory' ? child.children.size : child.data.byteLength,
      });
    }
    return entries;
  }
}
