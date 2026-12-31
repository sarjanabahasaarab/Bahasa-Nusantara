#!/usr/bin/env node
import { readdir, readFile, lstat, mkdir, writeFile, mkdtemp, rm } from 'node:fs/promises';
import { execFileSync } from 'node:child_process';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const source=path.join(root,'assets/system-seed');
const initSource=path.join(root,'src/runtime/os/userland/init.c');
const initLinker=path.join(root,'src/runtime/os/userland/init.ld');
const output=path.resolve(process.argv[2]??'bin/nusantara-system-seed.cpio');
const entries:{name:string;kind:'directory'|'file';mode:number;data:Buffer}[]=[];
async function walk(dir:string,relative=''):Promise<void>{
 const children=await readdir(dir,{withFileTypes:true});
 children.sort((a,b)=>a.name<b.name?-1:a.name>b.name?1:0);
 for(const child of children){
  const name=relative?relative+'/'+child.name:child.name;
  if(!/^[A-Za-z0-9._-]{1,63}$/u.test(child.name)||child.name==='.'||child.name==='..')throw new Error('Nama seed tidak aman: '+name);
  const full=path.join(dir,child.name),st=await lstat(full);
  if(st.isSymbolicLink()||(st.isFile()&&st.nlink!==1))throw new Error('Symlink/hardlink seed ditolak: '+name);
  if(st.isDirectory()){
   entries.push({name,kind:'directory',mode:0o040755,data:Buffer.alloc(0)});
   await walk(full,name);
  }else if(st.isFile()){
   entries.push({name,kind:'file',mode:(st.mode&0o111)?0o100755:0o100644,data:await readFile(full)});
  }else throw new Error('Jenis berkas seed tidak didukung: '+name);
 }
}
function hex(value:number):string{
 if(!Number.isSafeInteger(value)||value<0||value>0xffffffff)throw new RangeError('Nilai newc di luar batas 32-bit');
 return value.toString(16).padStart(8,'0');
}
const chunks:Buffer[]=[];let length=0;
function push(data:Buffer){chunks.push(data);length+=data.length;}
function pad(){const n=(4-(length&3))&3;if(n)push(Buffer.alloc(n));}
function append(name:string,mode:number,data:Buffer,ino:number,nlink:number){
 const nameBytes=Buffer.from(name+'\0','utf8');
 const fields=[ino,mode,0,0,nlink,0,data.length,0,0,0,0,nameBytes.length,0];
 push(Buffer.from('070701'+fields.map(hex).join(''),'ascii'));
 push(nameBytes);pad();push(data);pad();
}
const temp=await mkdtemp(path.join(os.tmpdir(),'nusantara-init-elf-'));
try{
 const initElf=path.join(temp,'init.elf');
 execFileSync(process.env.CLANG??'clang',[
  '--target=x86_64-unknown-none-elf','-std=c11','-O2','-ffreestanding','-fno-builtin',
  '-fno-stack-protector','-fno-pic','-fno-pie','-mno-red-zone','-nostdlib','-static',
  '-fuse-ld=lld','-Wl,-T,'+initLinker,'-Wl,--build-id=none',
  '-Wl,-z,max-page-size=0x1000',initSource,'-o',initElf
 ]);
 const initData=await readFile(initElf);
 if(initData.length===0)throw new Error('ELF /init hasil kompilasi kosong.');
 entries.push({name:'init',kind:'file',mode:0o100755,data:initData});
 await walk(source);
 entries.sort((a,b)=>a.name<b.name?-1:a.name>b.name?1:0);
 const seen=new Set<string>();
 for(const entry of entries){const folded=entry.name.toLowerCase();if(seen.has(folded))throw new Error('Nama seed bentrok: '+entry.name);seen.add(folded);}
 let ino=1;for(const entry of entries)append(entry.name,entry.mode,entry.data,ino++,entry.kind==='directory'?2:1);
 append('TRAILER!!!',0,Buffer.alloc(0),ino,1);
 const result=Buffer.concat(chunks);
 await mkdir(path.dirname(output),{recursive:true});
 await writeFile(output,result,{flag:'w'});
 console.log(JSON.stringify({output,entries:entries.length,bytes:result.length,format:'newc-070701',init:'static-elf64-x86_64',initLaunched:false}));
}finally{await rm(temp,{recursive:true,force:true});}
