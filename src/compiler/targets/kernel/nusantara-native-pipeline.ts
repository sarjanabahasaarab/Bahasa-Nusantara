import { NIRFunction } from '../../nir/function.js';
import { NusantaraX64IntegerLowerer } from './nusantara-x64-integer-lowerer.js';
import { NusantaraX64AllocatedLowerer } from './nusantara-x64-allocated-lowerer.js';
import { PenulisObjekELF64 } from './nusantara-elf64-object-writer.js';
import { LinkerNativeNusantara } from './nusantara-native-linker.js';
import { PembuatExecutableELF64 } from './nusantara-elf64-executable-builder.js';

export interface HasilPipelineNative {
  readonly kodeMesin:Uint8Array;
  readonly objekELF:Uint8Array;
  readonly executableELF:Uint8Array;
  readonly alamatEntry:bigint;
}
/** Jalur terintegrasi subset NIR i64 -> x86-64 -> ELF ET_REL -> link statis -> ELF ET_EXEC. */
export class PipelineNativeNusantara {
  public kompilasi(fn:NIRFunction,namaSimbol:string):HasilPipelineNative {
    const hasil=new NusantaraX64IntegerLowerer().turunkanFungsi(fn);
    const objek=new PenulisObjekELF64().tulis({namaSimbol,kode:hasil.bytes});
    const unit={nama:namaSimbol,kode:hasil.bytes,simbol:[{nama:namaSimbol,offset:0,ukuran:hasil.bytes.length}],relokasi:[]};
    const alamatDasar=0x400000n;
    const linked=new LinkerNativeNusantara().tautkan([unit],{alamatDasar,simbolEntry:namaSimbol});
    const executable=new PembuatExecutableELF64().buat({kode:linked.kode,alamatDasar,entryOffset:linked.entryOffset});
    return Object.freeze({kodeMesin:hasil.bytes.slice(),objekELF:objek,executableELF:executable,alamatEntry:alamatDasar+0x1000n+BigInt(linked.entryOffset)});
  }
  /** Jalur eksplisit NIR -> alokasi linear-scan/spill -> x86-64 -> ELF executable. */
  public kompilasiDenganAlokasi(fn:NIRFunction,namaSimbol:string):HasilPipelineNative {
    const hasil=new NusantaraX64AllocatedLowerer().turunkanFungsi(fn);
    const objek=new PenulisObjekELF64().tulis({namaSimbol,kode:hasil.bytes});
    const unit={nama:namaSimbol,kode:hasil.bytes,simbol:[{nama:namaSimbol,offset:0,ukuran:hasil.bytes.length}],relokasi:[]};
    const alamatDasar=0x400000n;
    const linked=new LinkerNativeNusantara().tautkan([unit],{alamatDasar,simbolEntry:namaSimbol});
    const executable=new PembuatExecutableELF64().buat({kode:linked.kode,alamatDasar,entryOffset:linked.entryOffset});
    return Object.freeze({kodeMesin:hasil.bytes.slice(),objekELF:objek,executableELF:executable,alamatEntry:alamatDasar+0x1000n+BigInt(linked.entryOffset)});
  }
}
