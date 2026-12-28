#!/usr/bin/env python3
"""Dijalankan di Termux. Mengemas data game untuk simulasi menjadi zip di folder Download, untuk dikirim lewat chat.

  python ambil_uji.py                    tahap 1: daftar arsip, berkas boot dan menu, lalu berkas-berkas terkecil
  python ambil_uji.py 2                  tahap 2: garasi (STREAML5RB), suara, peta kota, berkas di bawah 1,1 MB
  python ambil_uji.py 3                  tahap 3: kota (STREAML5RA), bodi semua mobil, vinil
  python ambil_uji.py N 12,40-45,900     tahap N: berkas dengan nomor itu di ZDIR.BIN, utuh
  python ambil_uji.py N 816:0:4M         hanya sebagian: nomor:awal:panjang (K dan M boleh)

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

# tahap yang daftarnya sudah tetap
TAHAP = {"2": """
788,407,980,1325,46,600,1260,215,1208,1,8-9,30,35,38,41,57,59-60,68,70-71,76,89,92,94,101,103,106,108,112,114,
125-127,130,142,149,155-156,160,171-172,175,180,185,192,202,210-211,213,217,229,231-233,235,243,266,271,273-27
4,281,284,292-293,309-310,314,325-326,331,337,340-341,346,350-351,358,361-363,372,374,376,382,384,386,388-389,
392,402,404,406,411-414,416,419,433,449,456-458,480-482,484,494,496-497,501,503,505-507,520,522,535,537-539,54
2-543,548,552,554,558,566-567,574,578-579,581-582,591-593,598,606,612,616,625,653,657,680-681,690,698,714,733,
738-739,764-769,791,795,812,826,840,843,849,851,860-862,864,872,886-889,903,906,912,919,928,934,942-943,953,95
9,964,966,970-971,978,981,985,991,1003,1008,1013,1019,1021,1025,1038,1040,1043,1050,1057,1060,1069,1072,1075,1
077,1089,1095,1097,1099,1106,1116,1120-1121,1125-1127,1132,1137,1143,1145-1146,1176,1180,1188,1194,1196,1211-1
213,1216,1218,1223,1225-1226,1233-1234,1236,1240,1247,1250,1252,1257,1263,1265,1267,1274,1282,1287,1289,1293-1
294,1297,1301-1303,1305-1308,1317,1319-1321,1334,1336-1337,1344,1349,257
""", "3": """
408,79,133,12,42,216,816:0:4M,256,
26,52-53,105,141,143,170,260,263,294,299,315,322,333,431,447,470,477,525,531,550,556,561,572,667,740,808,823,828,915,966,982,984,
1004,1009,1043,1047,1057,1068,1097,1108,1111,1124,1128,1131,1135,1159,1168,1182,1194,1197,1256,1258,1286,1322,1337,
106,127,340,410,864,872,934,1146
"""}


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
        self.tunda = min(self.tunda + len(r), 4 << 20)   # LZMA2 menahan paling banyak satu keping (2 MB) dan jendela pencarian


ZDIR = open(F + "ZDIR.BIN", "rb").read() if os.path.exists(F + "ZDIR.BIN") else sys.exit("GAGAL: " + F + "ZDIR.BIN tidak ada, jalankan ambil_data.sh dulu")
ISI = [struct.unpack_from("<6I", ZDIR, i) for i in range(0, len(ZDIR) // 24 * 24, 24)]


def satu(k, i, maks=0, dari=0, panjang=0):
    """tulis berkas nomor i (atau sebagian); False bila sudah melewati maks zip"""
    _, arsip, sektor, _, ukuran, _ = ISI[i]
    awal, z = sektor * SEKTOR, (ukuran + SEKTOR - 1) // SEKTOR * SEKTOR
    if panjang: awal, z = awal + dari, min(panjang, z - dari)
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


def angka(s): return int(s[:-1]) << {"K": 10, "M": 20}[s[-1]] if s[-1] in "KM" else int(s)


def tahap(n, daftar):
    k = Kemas(n)
    for r in "".join(",".join(daftar).split()).split(","):
        if ":" in r:
            i, a, m = r.split(":"); satu(k, int(i), 0, angka(a), angka(m)); continue
        i, _, j = r.partition("-")
        for q in range(int(i), int(j or i) + 1): satu(k, q)
    k.tutup(); return k


if __name__ == "__main__":
    a = sys.argv[1:]
    k = tahap(a[0], a[1:]) if len(a) > 1 else tahap(a[0], [TAHAP[a[0]]]) if a and a[0] in TAHAP else tahap1()
    print("SELESAI. Kirim", len(k.hasil), "file Carbon-uji dari folder Download ke chat")
