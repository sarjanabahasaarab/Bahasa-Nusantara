#!/usr/bin/env python3
"""Validate the minimum boot contract of a NUSANTARA newc initramfs."""
from __future__ import annotations
import argparse, stat, sys

MAGIC = b"070701"
def inspect(path: str) -> dict[str, object]:
    data = open(path, "rb").read()
    offset, entries, trailer_seen = 0, {}, False
    while offset < len(data):
        if len(data)-offset < 110: raise ValueError("Header newc terpotong.")
        header=data[offset:offset+110]
        if header[:6] != MAGIC: raise ValueError("Magic CPIO bukan newc 070701.")
        try: fields=[int(header[6+i*8:14+i*8],16) for i in range(13)]
        except ValueError: raise ValueError("Field header newc bukan heksadesimal.")
        mode,size,namesize=fields[1],fields[6],fields[11]
        if not 1 <= namesize <= 4096: raise ValueError("Panjang nama CPIO di luar batas.")
        offset += 110
        if offset+namesize > len(data): raise ValueError("Nama entri CPIO terpotong.")
        raw=data[offset:offset+namesize]
        if raw[-1:] != b"\\0" or b"\\0" in raw[:-1]: raise ValueError("Nama entri CPIO tidak valid.")
        try: name=raw[:-1].decode("utf-8","strict")
        except UnicodeDecodeError: raise ValueError("Nama entri CPIO bukan UTF-8.")
        offset=(offset+namesize+3)&~3
        if size > len(data)-offset: raise ValueError("Payload entri CPIO terpotong.")
        if name == "TRAILER!!!":
            if size: raise ValueError("Trailer CPIO memiliki payload.")
            trailer_seen=True
            offset=(offset+3)&~3
            if any(data[offset:]): raise ValueError("Data non-zero ditemukan setelah trailer CPIO.")
            break
        normalized=name.removeprefix("./")
        if not normalized or normalized.startswith("/") or any(p in ("",".","..") for p in normalized.split("/")):
            raise ValueError("Jalur entri CPIO tidak aman: "+name)
        if normalized in entries: raise ValueError("Entri CPIO duplikat: "+normalized)
        if not (stat.S_ISREG(mode) or stat.S_ISDIR(mode)): raise ValueError("Jenis entri CPIO tidak didukung: "+normalized)
        entries[normalized]=(mode,size)
        offset=(offset+size+3)&~3
    if not trailer_seen: raise ValueError("Trailer CPIO tidak ditemukan.")
    init=entries.get("init")
    if init is None or not stat.S_ISREG(init[0]) or not (init[0]&0o111) or init[1]==0:
        raise ValueError("Rootfs belum siap: /init harus berupa berkas reguler executable dan tidak kosong.")
    release=entries.get("etc/nusantara-release")
    if release is None or not stat.S_ISREG(release[0]) or release[1]==0:
        raise ValueError("Metadata /etc/nusantara-release wajib tersedia.")
    return {"entries":len(entries),"init_mode":oct(init[0]&0o777),"bytes":len(data)}
def main() -> int:
    parser=argparse.ArgumentParser(description=__doc__); parser.add_argument("archive"); args=parser.parse_args()
    try: result=inspect(args.archive)
    except (OSError,ValueError) as exc:
        print("[GAGAL] "+str(exc),file=sys.stderr); return 1
    print("[LULUS] Initramfs memenuhi kontrak minimum: "+str(result)); return 0
if __name__=="__main__": raise SystemExit(main())
