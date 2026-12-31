#!/usr/bin/env python3
import pathlib, subprocess, tempfile
ROOT=pathlib.Path(__file__).resolve().parents[2]
CHECK=ROOT/"scripts"/"verify-system-initramfs.py"
def archive(entries):
 out=bytearray()
 for ino,(name,mode,payload) in enumerate(entries,1):
  nb=name.encode()+b"\\0"; fields=[ino,mode,0,0,1,0,len(payload),0,0,0,0,len(nb),0]
  out+=b"070701"+b"".join(f"{v:08x}".encode() for v in fields)+nb
  out+=b"\\0"*((-len(out))%4); out+=payload; out+=b"\\0"*((-len(out))%4)
 nb=b"TRAILER!!!\\0"; fields=[len(entries)+1,0,0,0,1,0,0,0,0,0,0,len(nb),0]
 out+=b"070701"+b"".join(f"{v:08x}".encode() for v in fields)+nb
 out+=b"\\0"*((-len(out))%4); return bytes(out)
with tempfile.TemporaryDirectory(prefix="nusantara-initramfs-") as tmp:
 p=pathlib.Path(tmp)/"seed.cpio"
 p.write_bytes(archive([("init",0o100755,b"#!/bin/nusantara-init\\n"),("etc/nusantara-release",0o100644,b"NUSANTARA\\n")]))
 r=subprocess.run(["python3",str(CHECK),str(p)],capture_output=True,text=True); assert r.returncode==0,r.stderr
 p.write_bytes(archive([("etc/nusantara-release",0o100644,b"NUSANTARA\\n")]))
 r=subprocess.run(["python3",str(CHECK),str(p)],capture_output=True,text=True); assert r.returncode!=0 and "/init" in r.stderr
 p.write_bytes(archive([("../escape",0o100644,b"x")]))
 r=subprocess.run(["python3",str(CHECK),str(p)],capture_output=True,text=True); assert r.returncode!=0 and "tidak aman" in r.stderr
print("[LULUS] Phase 724: initramfs contract, executable mode, trailer, safe paths and rejection of missing /init.")
