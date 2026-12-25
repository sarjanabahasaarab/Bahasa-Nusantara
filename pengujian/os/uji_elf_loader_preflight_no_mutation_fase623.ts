import assert from 'node:assert/strict';
import { AddressSpace } from '../../src/runtime/os/memory/address-space.js';
import { ELF64UserLoader } from '../../src/runtime/os/process/elf-loader.js';

const space=new AddressSpace();
const before=space.getMappedPageCount();
const invalid=new Uint8Array(64);
const result=ELF64UserLoader.load(invalid,space);
assert.equal(result.success,false);
assert.equal(space.getMappedPageCount(),before,'ELF cacat harus ditolak sebelum mapping halaman.');
assert.deepEqual(space.getAllRegions(),[],'ELF cacat tidak boleh mendaftarkan region.');
console.log('[LULUS] ELF64 loader rejects invalid image before AddressSpace mutation.');
