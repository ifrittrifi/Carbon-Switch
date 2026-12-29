#!/usr/bin/env python3
"""Ubah empat fungsi cahaya per titik (epCalculateSphericalHarmonicsPOS16, _Vinyl, Diffuse, Ambient) hasil tools/terjemah_sim.py
menjadi C++ tanpa memori perantara: runtime/cahaya.inc.  Pakai: cahaya_asli.py <folder hasil terjemahan> <keluaran>
Kode aslinya lurus tanpa cabang di dalam putaran, jadi tiap baris bisa diikuti: isi tumpukan dan variabel bantu menjadi
variabel biasa, konstanta dibaca sekali di luar putaran, hitungan paired single menjadi vektor dua float."""
import re, sys
from pathlib import Path

def ambil(folder, alamat):
    for f in Path(folder).glob("*.cpp"):
        t = f.read_text()
        a = t.find(f'extern "C" void func_{alamat}(C *c) {{')
        if a >= 0:
            return t[a:t.index("\n}\n", a)].split("\n")[1:]
    sys.exit(alamat + " tidak ada")

class Ubah:
    def __init__(s, baris):
        s.keluar, s.awal = [], []
        s.sim = {1: ("sp", 0), 2: ("sda2", 0), 13: ("sda", 0)}
        s.jenis, s.tetap, s.gpr, s.nama, s.dobel = {}, {}, set(), set(), set()
        s.bingkai = -int(re.search(r"G\(1\)\+\((-\d+)\)", baris[0]).group(1))

    def g(s, n):
        n = int(n); v = s.sim.get(n)
        if v and v[0] == "angka": return f"{v[1]}u"
        if v and v[0] in ("sda2", "sda"): return f"(c->gpr[{2 if v[0] == 'sda2' else 13}]+({v[1]}))"
        if v and v[0] == "sp": sys.exit("alamat tumpukan dipakai sebagai angka")
        s.gpr.add(n); return f"g{n}"

    def alamat(s, e):
        """('sp'|'sda2'|'sda', jarak) atau ('ram', teks)"""
        m = re.fullmatch(r"(?:0u\+)?G\((\d+)\)(?:\+\((-?\d+)\))?", e)
        if m:
            v = s.sim.get(int(m[1]))
            if v and v[0] != "angka": return v[0], v[1] + int(m[2] or 0)
        return "ram", re.sub(r"G\((\d+)\)", lambda m: s.g(m[1]), e)

    def v(s, teks): return re.sub(r"G\((\d+)\)", lambda m: s.g(m[1]), teks)

    def konstanta(s, tempat, jarak, jenis):
        k = f"k{'a' if tempat == 'sda2' else 'b'}{abs(jarak)}{jenis}"
        if k not in s.tetap:
            a = f"c->gpr[{2 if tempat == 'sda2' else 13}]+({jarak})"
            s.tetap[k] = {"f": f"const float {k}=muat_f({a});", "v": f"const v2 {k}=muat_v({a});", "d": f"const double {k}=muat_d({a});"}[jenis]
        return k

    def set(s, n, teks): s.nama.add(int(n)); s.dobel.discard(int(n)); s.keluar.append(f"f{n}={teks};")

    def skalar(s, t):   # F0(n)/F1(n) -> lajur
        t = re.sub(r"F0\((\d+)\)", lambda m: f"d{m[1]}" if int(m[1]) in s.dobel else f"f{m[1]}[0]", t)
        return re.sub(r"F1\((\d+)\)", r"f\1[1]", t).replace("std::fma(", "fma1(").replace(">=-0.0", ">=0.0f").replace("1.0/std::sqrt(", "akar1(")

    def pasangan(s, a, b):
        A, B = (re.split(r"(F[01]\(\d+\))", x) for x in (a, b))
        if A[::2] != B[::2]: return f"v2{{{s.skalar(a)},{s.skalar(b)}}}"
        hasil = ""
        for i, (x, y) in enumerate(zip(A, B)):
            if i % 2 == 0: hasil += x; continue
            (p, m), (q, n) = (re.fullmatch(r"F([01])\((\d+)\)", z).groups() for z in (x, y))
            if m != n: return f"v2{{{s.skalar(a)},{s.skalar(b)}}}"
            hasil += f"f{m}" if (p, q) == ("0", "1") else f"rata{p}(f{m})" if p == q else sys.exit("lajur terbalik")
        m = re.fullmatch(r"\((.*)>=-0\.0\?(.*):(.*)\)", hasil)
        if m: return f"pilih({m[1]},{m[2]},{m[3]})"
        m = re.fullmatch(r"1\.0/std::sqrt\((.*)\)", hasil)
        if m: return f"akar({m[1]})"
        return hasil.replace("std::fma(", "fma2(")

    def baris(s, b):
        b = re.sub(r"^L[0-9A-F]{8}: ", "", b.strip())
        if not b or re.fullmatch(r"c->lr=\w+; func_805321[0-9A-F]{2}\(c\);", b): return   # _savefpr/_savegpr
        if re.fullmatch(r"c->lr=\w+; func_800852F4\(c\);", b):      # bNormalize(tumpukan+40, tumpukan+24)
            assert s.sim[3] == ("sp", 40) and s.sim[4] == ("sp", 24)
            s.jenis["t40v"] = s.jenis["t48v"] = "v2"; s.keluar.append("satuan(c,t24f,t28f,t32f,t40v,t48v);"); return
        if m := re.fullmatch(r"G\((\d+)\)=(.*);", b):
            n, e = int(m[1]), m[2]
            if k := re.fullmatch(r"L8\((.*)\)", e): t = f"L8c(D+{s.v(k[1])})"
            elif k := re.fullmatch(r"0u\+\(?(-?\w+?)u?\)?", e):
                s.sim[n] = ("angka", int(k[1], 0)); return
            elif (k := re.fullmatch(r"G\((\d+)\)\+\((-?\d+)\)", e)) and s.sim.get(int(k[1])):
                x = s.sim[int(k[1])]; s.sim[n] = (x[0], x[1] + int(k[2])); return
            else: t = re.sub(r"rol\((.*?),(\d+)\)&", lambda m: f"({m[1]}<<{m[2]})&", s.v(e))
            s.sim.pop(n, None); s.gpr.add(n); s.keluar.append(f"g{n}={t};"); return
        if m := re.fullmatch(r"pas\(c,(\d+),(.*)\);", b):
            isi, d = m[2], 0
            for i, h in enumerate(isi):
                d += (h == "(") - (h == ")")
                if h == "," and d == 0: return s.set(m[1], s.pasangan(isi[:i], isi[i + 1:]))
        if m := re.fullmatch(r"isi\(c,(\d+),(.*)\);", b):
            return s.set(m[1], f"rata((float)({s.skalar(m[2])}))")
        if m := re.fullmatch(r"F0\((\d+)\)=(\(.*\));", b):
            s.nama.add(int(m[1])); s.keluar.append(f"f{m[1]}[0]={s.skalar(m[2])};"); return
        if m := re.fullmatch(r"\{double p=(.*),q=(.*); F0\((\d+)\)=p; F1\((\d+)\)=q;\}", b):
            return s.set(m[3], f"v2{{{s.skalar(m[1])},{s.skalar(m[2])}}}")
        if m := re.fullmatch(r"FR\((\d+)\)=fctiw\(F0\((\d+)\),true\);", b):
            s.keluar.append(f"i{m[1]}=bulat(f{m[2]}[0]);"); s.jenis["i%s" % m[1]] = 1; return
        m = re.fullmatch(r"\{u32 e=(.*?); (.*)\}", b) or sys.exit("tidak dikenal: " + b)
        tempat, a = s.alamat(m[1]); p = m[2]
        slot = f"{'t' if tempat == 'sp' else 'u'}{abs(a)}" if tempat != "ram" else None
        if k := re.fullmatch(r"psql\(c,(\d+),e,([01]),(\d)\);", p):
            n, w, q = k.groups()
            if tempat in ("sda", "sda2"): return s.set(n, s.konstanta(tempat, a, "v"))
            if tempat == "sp": return s.set(n, slot + "v")
            return s.set(n, {"0": "muat_v", "5": "muat_s16", "7": "muat_s8"}[q] + ("1" if w == "1" else "") + f"({a})")
        if k := re.fullmatch(r"psqst\(c,(\d+),e,([01]),(\d)\);", p):
            n, w, q = k.groups()
            if tempat == "sp":
                if w == "0": s.jenis[slot + "v"] = "v2"; s.keluar.append(f"{slot}v=f{n};")
                else: s.jenis[slot] = "f"; s.keluar.append(f"{slot}f=f{n}[0];")
                return
            assert q == "6" and w == "0"; s.keluar.append(f"simpan_u8({a},f{n});"); return
        if k := re.fullmatch(r"F0\((\d+)\)=F1\(\1\)=sf\(L32\(e\)\);", p):
            if tempat == "sda2": return s.set(k[1], f"rata({s.konstanta(tempat, a, 'f')})")
            if tempat == "ram": return s.set(k[1], f"rata(muat_f({a}))")
            return s.set(k[1], f"rata({slot}f)" if s.jenis[slot] == "f" else f"rata(ke_f({slot}i))")
        if k := re.fullmatch(r"S32\(e,fs\(F0\((\d+)\)\)\);", p):
            s.jenis[slot] = "f"; s.keluar.append(f"{slot}f=f{k[1]}[0];"); return
        if k := re.fullmatch(r"S32\(e,G\((\d+)\)\);", p):
            s.jenis[slot] = "i"; s.keluar.append(f"{slot}i={s.g(k[1])};"); return
        if k := re.fullmatch(r"S64\(e,FR\((\d+)\)\);", p):
            t = f"t{a + 4}"; s.jenis[t] = "i"; s.keluar.append(f"{t}i=i{k[1]};"); return
        if k := re.fullmatch(r"G\((\d+)\)=L32\(e\);", p):
            n = int(k[1]); s.sim.pop(n, None); s.gpr.add(n)
            if tempat == "sp" and a >= s.bingkai: s.keluar.append(f"g{n}=muat_i(c->gpr[1]+{a - s.bingkai});")
            elif tempat == "ram": s.keluar.append(f"g{n}=muat_i({a});")
            else: s.keluar.append(f"g{n}={slot}i;" if s.jenis[slot] == "i" else f"g{n}=ke_i({slot}f);")
            return
        if k := re.fullmatch(r"FR\((\d+)\)=L64\(e\);", p):
            n = k[1]; s.dobel.add(int(n)); s.jenis["d" + n] = 1
            s.keluar.append(f"d{n}={s.konstanta(tempat, a, 'd')};" if tempat != "sp" else f"d{n}=dari_bit(t{a + 4}i);"); return
        if k := re.fullmatch(r"S8\(e,G\((\d+)\)\);", p):
            s.keluar.append(f"D[{a}]=(uint8_t){s.g(k[1])};"); return
        if k := re.fullmatch(r"G\((\d+)\)=L8\(e\);", p):
            n = int(k[1]); s.sim.pop(n, None); s.gpr.add(n); s.keluar.append(f"g{n}=D[{a}];"); return
        sys.exit("tidak dikenal: " + b)

def fungsi(folder, alamat, nama):
    B = ambil(folder, alamat); u = Ubah(B)
    mt = next(i for i, b in enumerate(B) if "sim_mtspr(c,917" in b) - 2
    # badan putaran: dari sesudah pembacaan indeks sampai penanda "sudah dihitung" ditulis
    a = next(i for i, b in enumerate(B) if i > mt and re.search(r"&0x1u; rc", b)) - 4 + 0
    while not re.match(r"L[0-9A-F]{8}: G\(\d+\)=rol\(G\(\d+\),2\)", B[a]): a -= 1
    lompat = next(i for i in range(a, len(B)) if "goto" in B[i])
    z = max(i for i, b in enumerate(B) if re.search(r"S8\(e,G", b))
    idx = [re.search(r"G\((\d+)\)=L\d+\(", x)[1] for x in B[a - 3:a]]
    simpan = re.compile(r"\{u32 e=G\(1\)\+\(\d+\); (S64\(e,FR\(\d+\)\);|psqst\(c,(1[4-9]|2\d|3[01]),e,0,0\);|S32\(e,G\((2[5-9]|3[01])\)\);)\}")
    mulai = True
    for i in range(1, mt):
        b = B[i]
        if mulai and simpan.fullmatch(b): continue
        if re.match(r"(L[0-9A-F]{8}: )?(cmpS|if \(crb|goto )", b): mulai = False; continue
        u.baris(b)
    awal, u.keluar = u.keluar, []
    for x in idx: u.sim.pop(int(x), None); u.gpr.add(int(x))
    for i in range(a, z + 1):
        if i == lompat: u.keluar.append("if (gs&1) continue;"); continue
        b = B[i]
        if m := re.fullmatch(r"G\((\d+)\)=rol\(G\(\1\),0\)&0x1u; rc\(c,G\(\1\)\);", b):
            u.keluar.append(f"const uint32_t gs=g{m[1]};"); continue
        u.baris(b)
    O = [f"// {nama}", f"static void cahaya_{alamat}(CpuContext *c, const IndeksCahaya &ix) {{", "    uint8_t *const D = CAHAYA_DASAR;"]
    O.append("    uint32_t " + ",".join(f"g{n}={'c->gpr[%d]' % n if 3 <= n <= 10 else '0'}" for n in sorted(u.gpr)) + ";")
    O.append("    v2 " + ",".join(f"f{n}{{}}" for n in sorted(u.nama)) + ";")
    for k, j in sorted(u.jenis.items()):
        O.append("    " + ("uint32_t %s=0;" % k if k[0] == "i" else "double %s=0;" % k if k[0] == "d" else "v2 %s{};" % k if j == "v2" else "float %sf=0; uint32_t %si=0;" % (k, k)))
    O += ["    " + t for t in u.tetap.values()] + ["    " + x for x in awal]
    O += ["    for (uint32_t n = 0; n < ix.n; n++) {", f"        ix.baca(D, n, g{idx[0]}, g{idx[1]}, g{idx[2]});"] + ["        " + x for x in u.keluar] + ["    }", "}"]
    return "\n".join(O)

if __name__ == "__main__":
    folder, ke = sys.argv[1:3]
    t = "// Dibuat oleh tools/cahaya_asli.py dari main.dol. Jangan disunting.\n"
    for a, n in (("801733C8", "epCalculateSphericalHarmonicsPOS16"), ("80173C44", "epCalculateSphericalHarmonicsPOS16_Vinyl"), ("80174568", "epCalculateSphericalHarmonicsDiffusePOS16"), ("80174A8C", "epCalculateSphericalHarmonicsAmbientPOS16")):
        t += fungsi(folder, a, n) + "\n"
    Path(ke).write_text(t); print("cahaya_asli: ok", t.count("\n"), "baris")
