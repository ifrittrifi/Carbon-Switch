#!/usr/bin/env python3
"""Susun data uji untuk simulasi dari zip buatan ambil_uji.py.
  susun_uji.py <folder files> <Carbon-uji*.zip ...>
Berkas dibuat berlubang seukuran aslinya; bagian yang ada dicatat di <nama>.ada (awal akhir per baris)."""
import io, lzma, os, struct, sys, zipfile
F = sys.argv[1]
ada = {}
for z in sys.argv[2:]:
    d = io.BytesIO(lzma.decompress(zipfile.ZipFile(z).read("bagian.xz"))); n = 0
    while h := d.read(4):
        nama = d.read(struct.unpack("<I", h)[0]).decode()
        if nama.startswith("/") or ".." in nama: sys.exit("nama aneh: " + nama)
        a, m = struct.unpack("<QI", d.read(12)); isi = d.read(m)
        p = os.path.join(F, nama); os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "r+b" if os.path.exists(p) else "wb") as f: f.seek(a); f.write(isi)
        ada.setdefault(nama, []).append((a, a + m)); n += m
    print(z, n // 1048576, "MB")
for nama, r in ada.items():
    p = os.path.join(F, nama) + ".ada"
    if os.path.exists(p): r += [tuple(map(int, l.split())) for l in open(p)]
    g = []
    for a, b in sorted(r):
        if g and a <= g[-1][1]: g[-1][1] = max(b, g[-1][1])
        else: g.append([a, b])
    open(p, "w").write("".join(f"{a} {b}\n" for a, b in g))
