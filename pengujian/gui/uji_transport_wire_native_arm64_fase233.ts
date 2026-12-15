import { strict as assert } from 'node:assert';
import { TransportWireNativeARM64, BindingWireNativeARM64 } from '../../src/gui/platform/arm64-native-wire-transport';
import { KesalahanAdapterFramebufferARM64 } from '../../src/gui/platform/arm64-native-framebuffer-adapter';

async function main(): Promise<void> {
  let active = true;
  const calls: Array<{handle:number; bytes:Uint8Array; count:number}> = [];
  const binding: BindingWireNativeARM64 = {
    versiABI: () => 1,
    executeWire: (handle, bytes, count) => {
      calls.push({handle, bytes: new Uint8Array(bytes), count});
      return {status:0, commandsProcessed:count, pixelsWritten:count, surfaceStatus:0};
    },
  };
  const transport = new TransportWireNativeARM64(binding, 9, {masihAktif:()=>active});
  const batch = [{kind:'pixel' as const,x:3,y:4,red:1,green:2,blue:3,alpha:255}];
  const result = await transport.kirim(batch);
  assert.equal(result.commandsProcessed,1);
  assert.equal(calls[0].handle,9);
  assert.equal(calls[0].count,1);
  assert.equal(calls[0].bytes.length,24);
  assert.deepEqual([...calls[0].bytes.slice(0,4)],[1,0,0,0]);

  const badStatus = new TransportWireNativeARM64({
    versiABI:()=>1,
    executeWire:()=>({status:2,commandsProcessed:0,pixelsWritten:0,surfaceStatus:1}),
  },10,{masihAktif:()=>true});
  await assert.rejects(()=>badStatus.kirim(batch),
    (e:unknown)=>e instanceof KesalahanAdapterFramebufferARM64 && e.kode==='EKSEKUSI_NATIVE_GAGAL');

  const partial = new TransportWireNativeARM64({
    versiABI:()=>1,
    executeWire:()=>({status:0,commandsProcessed:0,pixelsWritten:0,surfaceStatus:0}),
  },11,{masihAktif:()=>true});
  await assert.rejects(()=>partial.kirim(batch),
    (e:unknown)=>e instanceof KesalahanAdapterFramebufferARM64 && e.kode==='EKSEKUSI_NATIVE_GAGAL');

  const invalidSurface = new TransportWireNativeARM64({
    versiABI:()=>1,
    executeWire:()=>({status:0,commandsProcessed:1,pixelsWritten:1,surfaceStatus:2}),
  },12,{masihAktif:()=>true});
  await assert.rejects(()=>invalidSurface.kirim(batch),
    (e:unknown)=>e instanceof KesalahanAdapterFramebufferARM64 &&
      e.kode==='EKSEKUSI_NATIVE_GAGAL' && /Surface framebuffer/.test(e.message));

  active=false;
  await assert.rejects(()=>transport.kirim(batch),
    (e:unknown)=>e instanceof KesalahanAdapterFramebufferARM64 && e.kode==='LEASE_TIDAK_AKTIF');
  await transport.tutup();
  assert.equal(transport.status(),'ditutup');
  await assert.rejects(()=>transport.kirim(batch),
    (e:unknown)=>e instanceof KesalahanAdapterFramebufferARM64 && e.kode==='ADAPTER_DITUTUP');

  assert.throws(()=>new TransportWireNativeARM64(binding,0,{masihAktif:()=>true}),/Handle/);
  assert.throws(()=>new TransportWireNativeARM64({...binding,versiABI:()=>7},1,{masihAktif:()=>true}),
    (e:unknown)=>e instanceof KesalahanAdapterFramebufferARM64 && e.kode==='ABI_TIDAK_COCOK');
  assert.throws(()=>new TransportWireNativeARM64(binding,1,{masihAktif:()=>false}),
    (e:unknown)=>e instanceof KesalahanAdapterFramebufferARM64 && e.kode==='LEASE_TIDAK_AKTIF');
  console.log('Phase 233 ARM64 wire FFI transport: 14 assertions passed');
}
void main();
