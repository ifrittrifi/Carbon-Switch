#!/usr/bin/env python3
"""Dijalankan di Termux. Mengemas data game untuk simulasi menjadi zip di folder Download, untuk dikirim lewat chat.

  python ambil_uji.py                    tahap 1: daftar arsip, berkas boot dan menu, lalu berkas-berkas terkecil
  python ambil_uji.py N 12,40-45,900     tahap N: berkas dengan nomor itu di ZDIR.BIN, utuh

Tiap zip paling besar 28 MB (batas unggah chat). Isinya bagian.xz: berulang
{panjang nama u32, nama, offset u64, panjang u32, isi}; dibuka tools/susun_uji.py.
ZDIR.BIN: 24 byte per berkas, little endian: hash nama, nomor ZZDATA, sektor awal, sektor total, ukuran, sidik."""
import glob, lzma, os, struct, sys, zipfile

SD = os.environ.get("SD", "/storage/emulated/0")
F = SD + "/Carbon-Switch/game/files/NFS/"
BATAS = int(os.environ.get("BATAS", 28 << 20))
MAKS_ZIP = int(os.environ.get("MAKS_ZIP", 3))      # tahap 1 saja
KEPING = 256 << 10
SEKTOR = 2048

AWAL = r"""
GLOBAL\GLOBALA.BUN GLOBAL\GLOBALB.LZC GLOBAL\GLOBALB.BUN GLOBAL\ATTRIBUTES.BIN GLOBAL\FE_ATTRIB.BIN GLOBAL\GAMEPLAY.BIN GLOBAL\GAMEPLAY.LZC
GLOBAL\GLOBALMEMORYFILE.BIN GLOBAL\CARHEADERSMEMORYFILE.BIN GLOBAL\UNIQUEBOOTTEXTURES.BIN GLOBAL\DYNTEX.BIN GLOBAL\WMDYNTEX.BIN
GLOBAL\PERMANENTMEMORYFILE.BIN GLOBAL\FRONTENDMEMORYFILE.BIN GLOBAL\INGAMEMEMORYFILE.BIN GLOBAL\DEMO_MARKETING.BUN
LANGUAGES\ENGLISH_GLOBAL.BIN LANGUAGES\ENGLISH_FRONTEND.BIN LANGUAGES\ENGLISH_INGAME.BIN LANGUAGES\LANGUAGETEXTURES.BIN
HOMEMENU\HOMEBTN.ARC HOMEMENU\HOMEBTN_ENG.ARC HOMEMENU\HOMEBTNICON.TPL HOMEMENU\HOMEBUTTONSE.BRSAR HOMEMENU\SPEAKERSE.ARC HOMEMENU\HOME.CSV
FRONTEND\FRONTB1.LZC FRONTEND\FRONTB1.BUN FRONTEND\FRONTB2.BUN FRONTEND\FRONTB2.LZC FRONTEND\FRONTA.BUN FRONTEND\LOGOS.BIN
FRONTEND\PLATFORMS\PLATFORMCRIB.BIN
CARS\WHEELS\GEOMETRY.BIN CARS\WHEELS\TEXTURES.BIN CARS\BRAKES\GEOMETRY.BIN CARS\BRAKES\TEXTURES.BIN CARS\EXHAUST\GEOMETRY.BIN
CARS\EXHAUST\TEXTURES.BIN CARS\PLATES\GEOMETRY.BIN CARS\PLATES\TEXTURES.BIN CARS\SPOILER\GEOMETRY.BIN CARS\SPOILER\TEXTURES.BIN
GLOBAL\INGAMEA.BUN GLOBAL\INGAMEB.LZC GLOBAL\INGAMEB.BUN GLOBAL\HUDTEXRACE.BIN TRACKS\L5RB.BUN TRACKS\HOTPOSITIONL5RB.HOT
""".split()


def hash_nama(s):
    h = 0xFFFFFFFF
    for c in s.upper().replace("/", "\\").encode(): h = (h * 33 + c) & 0xFFFFFFFF
    return h


class Kemas:
    def __init__(self, tahap):
        self.nama = f"{SD}/Download/Carbon-uji{tahap}"
        for f in glob.glob(self.nama + "*.zip"): os.remove(f)
        self.n, self.hasil = 0, []
        self.baru()

    def baru(self):
        self.n += 1; self.c = lzma.LZMACompressor(preset=2); self.b = bytearray(); self.tunda = 0

    def tutup(self):
        self.b += self.c.flush()
        p = f"{self.nama}-{self.n}.zip"
        with zipfile.ZipFile(p, "w", zipfile.ZIP_STORED) as z: z.writestr("bagian.xz", bytes(self.b))
        self.hasil.append(p); print(p, f"{os.path.getsize(p) / 1048576:.1f} MB", flush=True)

    def muat(self, n):
        """Masih cukup untuk n byte walau tidak termampatkan? Data yang masih di dalam pemampat ikut dihitung."""
        return len(self.b) + self.tunda + n + 65536 < BATAS

    def tulis(self, nama, a, d):
        nama = nama.encode()
        r = struct.pack("<I", len(nama)) + nama + struct.pack("<QI", a, len(d)) + d
        x = self.c.compress(r); self.b += x
        self.tunda = 0 if len(x) > 65536 else self.tunda + len(r)


ZDIR = open(F + "ZDIR.BIN", "rb").read() if os.path.exists(F + "ZDIR.BIN") else sys.exit("GAGAL: " + F + "ZDIR.BIN tidak ada, jalankan ambil_data.sh dulu")
ISI = [struct.unpack_from("<6I", ZDIR, i) for i in range(0, len(ZDIR) // 24 * 24, 24)]


def satu(k, i, maks=0):
    """tulis berkas nomor i; False bila sudah melewati maks zip"""
    _, arsip, sektor, _, ukuran, _ = ISI[i]
    awal, z = sektor * SEKTOR, (ukuran + SEKTOR - 1) // SEKTOR * SEKTOR
    with open(f"{F}ZZDATA{arsip}.BIN", "rb") as f:
        f.seek(awal)
        for o in range(0, z, KEPING):
            m = min(KEPING, z - o)
            if not k.muat(m):
                if maks and k.n >= maks: return False
                k.tutup(); k.baru()
            k.tulis(f"NFS/ZZDATA{arsip}.BIN", awal + o, f.read(m))
    return True


def tahap1():
    k = Kemas(1); k.tulis("NFS/ZDIR.BIN", 0, ZDIR)
    nomor = {}
    for i, e in enumerate(ISI): nomor.setdefault(e[0], []).append(i)
    urut = []
    for n in AWAL:
        ada = nomor.get(hash_nama(n), [])[:1]
        print(n, f"{ISI[ada[0]][4] / 1024:.0f} KB" if ada else "-")
        urut += [i for i in ada if i not in urut]
    kecil = sorted((e[4], i) for i, e in enumerate(ISI) if i not in urut)
    n = 0
    for i in urut + [i for _, i in kecil]:
        if not satu(k, i, MAKS_ZIP): break
        n += 1
    print(n, "dari", len(ISI), "berkas ikut")
    k.tutup(); return k


def tahap(n, daftar):
    k = Kemas(n)
    for r in ",".join(daftar).split(","):
        i, _, j = r.partition("-")
        for q in range(int(i), int(j or i) + 1): satu(k, q)
    k.tutup(); return k


if __name__ == "__main__":
    k = tahap(sys.argv[1], sys.argv[2:]) if len(sys.argv) > 2 else tahap1()
    print("SELESAI. Kirim", len(k.hasil), "file Carbon-uji dari folder Download ke chat")
