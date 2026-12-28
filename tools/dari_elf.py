#!/usr/bin/env python3
"""Buat peta fungsi untuk WiiCompiled dari tabel simbol NfsMWRelease.elf (ada di disc; kodenya sama persis dengan main.dol).
  dari_elf.py <NfsMWRelease.elf> <carbon-map.txt> [carbon-simbol.txt]"""
import struct, sys
e = open(sys.argv[1], "rb").read()
u = lambda f, o: struct.unpack_from(">" + f, e, o)
sh, n = u("I", 32)[0], u("H", 48)[0]
S = [u("10I", sh + i*40) for i in range(n)]
kode = [(s[3], s[3] + s[5]) for s in S if s[1] == 1 and s[2] & 4]
t = next(s for s in S if s[1] == 2); teks = S[t[6]][4]
fungsi, simbol = {}, []
for i in range(t[5] // 16):
    a, v, z, info, _, sek = u("IIIBBH", t[4] + i*16)
    nama = e[teks + a:e.index(b"\0", teks + a)].decode("latin1")
    if not v or info & 15 not in (0, 1, 2) or not nama: continue
    simbol.append((v, z, info & 15, nama))
    if info & 15 == 2 and any(a <= v < b for a, b in kode): fungsi.setdefault(v, nama)
with open(sys.argv[2], "w") as f:
    for v in sorted(fungsi): f.write(f"{v:08x} fn_{v:08X}\n")
if len(sys.argv) > 3:
    with open(sys.argv[3], "w") as f:
        for v, z, j, nama in sorted(simbol): f.write(f"{v:08X} {z:X} {'-VF'[j]} {nama}\n")
print(len(fungsi), "fungsi")
