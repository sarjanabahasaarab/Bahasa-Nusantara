import assert from 'node:assert/strict';
import { chmod, link, mkdir, mkdtemp, rm, symlink, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import path from 'node:path';
import { generateKeyPairSync, sign } from 'node:crypto';
import {
 createRootfsManifest, serializeRootfsManifest,
 verifyRootfsManifest, verifyRootfsManifestSignature,
} from '../../src/build/rootfs-manifest.js';

const root=await mkdtemp(path.join(tmpdir(),'nusantara-rootfs-'));
const outside=await mkdtemp(path.join(tmpdir(),'nusantara-outside-'));
try {
 await mkdir(path.join(root,'bin'));
 await mkdir(path.join(root,'etc'));
 await writeFile(path.join(root,'bin','nusantara'),'NUSANTARA-KERNEL');
 await chmod(path.join(root,'bin','nusantara'),0o755);
 await writeFile(path.join(root,'etc','os-release'),'NAME=NUSANTARA\nVERSION=1.2.3\n');
 const manifest=await createRootfsManifest(root,'1.2.3');
 assert.equal(manifest.formatVersion,1);
 assert.deepEqual(manifest.entries.map(e=>e.path),['bin','bin/nusantara','etc','etc/os-release']);
 const binary=manifest.entries.find(e=>e.path==='bin/nusantara')!;
 assert.equal(binary.kind,'file');
 assert.equal(binary.mode,0o755);
 assert.equal(binary.sha256?.length,64);
 assert.equal(await verifyRootfsManifest(root,manifest),true);

 const {publicKey,privateKey}=generateKeyPairSync('ed25519');
 const canonical=Buffer.from(serializeRootfsManifest(manifest),'utf8');
 const signature=sign(null,canonical,privateKey);
 const publicPem=publicKey.export({type:'spki',format:'pem'}).toString();
 assert.equal(verifyRootfsManifestSignature(manifest,signature,publicPem),true);
 const corruptSignature=Buffer.from(signature);corruptSignature[0]^=0x01;
 assert.equal(verifyRootfsManifestSignature(manifest,corruptSignature,publicPem),false);

 await writeFile(path.join(root,'etc','os-release'),'TAMPERED');
 assert.equal(await verifyRootfsManifest(root,manifest),false,'Perubahan byte harus menggagalkan verifikasi.');

 await symlink(outside,path.join(root,'escape'));
 await assert.rejects(()=>createRootfsManifest(root,'1.2.3'),/Symlink ditolak/u);
 await rm(path.join(root,'escape'));

 await writeFile(path.join(root,'café'),'unsupported');
 await assert.rejects(()=>createRootfsManifest(root,'1.2.3'),/Jalur rootfs tidak aman/u);
 await rm(path.join(root,'café'));

 await writeFile(path.join(root,'A'),'one');
 await writeFile(path.join(root,'a'),'two');
 await assert.rejects(()=>createRootfsManifest(root,'1.2.3'),/bentrok huruf besar\/kecil/u);
 await rm(path.join(root,'A'));await rm(path.join(root,'a'));

 await link(path.join(root,'bin','nusantara'),path.join(root,'bin','hardlink'));
 await assert.rejects(()=>createRootfsManifest(root,'1.2.3'),/Hard link ditolak/u);
 await rm(path.join(root,'bin','hardlink'));

 assert.throws(()=>serializeRootfsManifest({...manifest,rootfsVersion:'not-semver'}),/Manifest rootfs tidak valid/u);
 assert.throws(()=>serializeRootfsManifest({...manifest,entries:[
  ...manifest.entries,{path:'C:/outside',kind:'file',size:0,mode:0o644,sha256:'0'.repeat(64)}
 ]}),/Jalur rootfs tidak aman/u);
 console.log('[LULUS] Phase 633: rootfs manifest, SHA-256, symlink/hardlink policy, tamper detection and Ed25519 signature.');
} finally {
 await rm(root,{recursive:true,force:true});
 await rm(outside,{recursive:true,force:true});
}
