#!/usr/bin/env python3
"""Pastikan semua fungsi di runtime/hooks.inc tetap dipanggil lewat namanya, bukan disalin ke pemanggilnya.
  periksa_terjemahan.py <folder functions>"""
import os, re, sys
from collections import Counter
akar = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, akar)
from daftar_hook import daftar
kait = daftar()
salah, ada = Counter(), set()
for nama in os.listdir(sys.argv[1]):
    if not nama.endswith(".cpp"): continue
    ada.add(nama[5:13])
    isi = open(os.path.join(sys.argv[1], nama)).read()
    salah.update(a for a in re.findall(r"// inline leaf 0x([0-9A-F]{8})|func_([0-9A-F]{8})_statefree", isi) for a in a if a in kait)
for a in sorted(kait - ada): salah[a + " (tidak diterjemahkan)"] += 1
for a, n in sorted(salah.items()): print(f"hook {a} terlewati di {n} tempat")
if salah: sys.exit("terjemahan salah: hook di atas tidak akan bekerja")
# penerjemah melewati fungsi yang gagal dibaca tanpa menghentikan build: laporkan namanya di sini
peta = {l.split()[0].upper() for l in open(os.path.join(akar, "..", "carbon-map.txt")) if l.strip()}
nama = {}
for l in open(os.path.join(akar, "..", "carbon-simbol.txt")):
    a, _, j, n = l.rstrip("\n").split(" ", 3)
    if j == "F": nama.setdefault(a, n)
hilang = sorted(peta - ada)
print(f"fungsi di peta: {len(peta)}, diterjemahkan: {len(peta & ada)}, TERLEWAT: {len(hilang)}")
for a in hilang[:200]: print("  terlewat", a, nama.get(a, "?"))
print(f"terjemahan: {len(kait)} hook utuh")
