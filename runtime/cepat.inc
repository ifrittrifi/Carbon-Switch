// Pengganti native untuk fungsi game yang paling memakan CPU (hasilnya sama dengan kode asli). Disertakan sesudah curang.inc.
#ifndef __SWITCH__
bool g_simCek;   // perintah skrip "cek 1"
#endif
// Cahaya per titik (bagian terberat thread game). Isi putarannya diterjemahkan oleh tools/cahaya_asli.py menjadi hitungan
// langsung di register (cahaya.inc); di sini pembacaan indeks titiknya. Susunan indeks: bit 1 = koordinat, 2 = warna,
// 3 = normal, 4 = posisi 16 bit; 32 = tiga indeks 8 bit, 60 = tiga indeks 16 bit; 0x80 = ada kepala 3 byte dan indeks warna
// kedua. Tabel aslinya tidak lengkap: rangka trailer kotak (susunan 22) selalu memakai titik 0 sehingga warnanya sampah.
typedef float v2 __attribute__((ext_vector_type(2)));
typedef int32_t i2 __attribute__((ext_vector_type(2)));
#define SISIP static inline __attribute__((always_inline))
#define CAHAYA_DASAR g_nfsDasar
SISIP uint32_t ke_i(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
SISIP float ke_f(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
SISIP uint32_t muat_i(uint32_t a) { uint32_t u; memcpy(&u, g_nfsDasar + a, 4); return __builtin_bswap32(u); }
SISIP float muat_f(uint32_t a) { return ke_f(muat_i(a)); }
SISIP v2 muat_v(uint32_t a) { return v2{muat_f(a), muat_f(a + 4)}; }
SISIP double muat_d(uint32_t a) { const uint64_t u = uint64_t(muat_i(a)) << 32 | muat_i(a + 4); double d; memcpy(&d, &u, 8); return d; }
SISIP double dari_bit(uint32_t rendah) { const uint64_t u = 0x43300000ull << 32 | rendah; double d; memcpy(&d, &u, 8); return d; }
SISIP void p32_ke(uint8_t *p, uint32_t v) { v = __builtin_bswap32(v); memcpy(p, &v, 4); }
SISIP uint32_t L8c(const uint8_t *p) { return *p; }
SISIP uint32_t be16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return __builtin_bswap16(v); }
SISIP float muat_s161f(uint32_t a) { return float(int16_t(be16(g_nfsDasar + a))) * (1.0f / 4096); }
SISIP v2 muat_s16(uint32_t a) { return v2{muat_s161f(a), muat_s161f(a + 2)}; }
SISIP v2 muat_s161(uint32_t a) { return v2{muat_s161f(a), 1.0f}; }
SISIP v2 muat_s8(uint32_t a) { return v2{float(int8_t(g_nfsDasar[a])) * (1.0f / 64), float(int8_t(g_nfsDasar[a + 1])) * (1.0f / 64)}; }
SISIP v2 muat_s81(uint32_t a) { return v2{float(int8_t(g_nfsDasar[a])) * (1.0f / 64), 1.0f}; }
SISIP v2 rata(float f) { return v2{f, f}; }
SISIP v2 rata0(v2 a) { return a.xx; }
SISIP v2 rata1(v2 a) { return a.yy; }
SISIP v2 pilih(v2 a, v2 b, v2 c) { return a >= v2{0, 0} ? b : c; }
SISIP float fma1(float a, float b, float c) { return __builtin_fmaf(a, b, c); }
SISIP float akar1(float a) { return 1.0f / __builtin_sqrtf(a); }
SISIP v2 akar(v2 a) { return v2{akar1(a.x), akar1(a.y)}; }
#ifdef __aarch64__
SISIP v2 fma2(v2 a, v2 b, v2 c) { return (v2)vfma_f32((float32x2_t)c, (float32x2_t)a, (float32x2_t)b); }
SISIP void simpan_u8(uint32_t a, v2 v) {
    const uint32x2_t u = vmin_u32(vcvt_u32_f32(vmul_n_f32((float32x2_t)v, 128.0f)), vdup_n_u32(255));   // NaN dan negatif menjadi 0
    g_nfsDasar[a] = uint8_t(vget_lane_u32(u, 0)); g_nfsDasar[a + 1] = uint8_t(vget_lane_u32(u, 1));
}
SISIP uint32_t bulat(float f) { return f != f ? 0x80000000u : uint32_t(vcvts_s32_f32(f)); }
#else
SISIP v2 fma2(v2 a, v2 b, v2 c) { return v2{fma1(a.x, b.x, c.x), fma1(a.y, b.y, c.y)}; }
SISIP void simpan_u8(uint32_t a, v2 v) { for (int i = 0; i < 2; i++) { const float f = v[i] * 128.0f; g_nfsDasar[a + i] = uint8_t(f > 0 ? std::min(f, 255.0f) : 0); } }
SISIP uint32_t bulat(float f) { return f != f || f <= -2147483648.0f ? 0x80000000u : f >= 2147483648.0f ? 0x7FFFFFFFu : uint32_t(int32_t(f)); }
#endif
// bNormalize asli (8 langkah kecil di tumpukan game di bawah r1), dipakai sekali tiap panggilan
static void satuan(CpuContext *c, float x, float y, float z, v2 &xy, v2 &z0) {
    const uint32_t a = c->gpr[1] - 0x180;
    p32(a, ke_i(x)); p32(a + 4, ke_i(y)); p32(a + 8, ke_i(z));
    game(c, 0x800852F4, a + 16, a);
    xy = muat_v(a + 16); z0 = v2{muat_f(a + 24), 0};
}
struct IndeksCahaya {
    uint32_t n, alamat, langkah; uint8_t l0, l1, l2, o1, o2;
    void baca(const uint8_t *D, uint32_t i, uint32_t &a, uint32_t &b, uint32_t &c) const {
        const uint8_t *p = D + alamat + i * langkah;
        a = l0 ? be16(p) : *p; b = l1 ? be16(p + o1) : p[o1]; c = l2 ? be16(p + o2) : p[o2];
    }
};
#include "cahaya.inc"
static bool cahaya_siap(CpuContext *c, IndeksCahaya &ix) {
    const uint32_t f = c->gpr[9], s = f & 63, konteks = g32(c->gpr[1] + 12);
    if (!konteks || g32(konteks)) return false;                              // aslinya langsung keluar
    if (s & 1 || (s > 30 && s != 32 && s != 60)) return false;
    for (int i : {3, 4, 6, 7, 8}) if (!nfs_ram(c->gpr[i])) return false;
    const uint32_t uv = s >> 1 & 1;
    ix.n = int32_t(c->gpr[10]) > 0 ? c->gpr[10] : 0;
    ix.alamat = c->gpr[8] + (f & 0x80 ? 3 : 0);
    ix.l0 = s == 60 || (s >> 4 & 1); ix.l1 = s == 60 || (s >> 3 & 1); ix.l2 = s == 60 || (s >> 2 & 1);
    if (s == 32) ix.l0 = ix.l1 = ix.l2 = 0;
    ix.o1 = 1 + ix.l0; ix.o2 = ix.o1 + 1 + ix.l1;
    ix.langkah = ix.o2 + 1 + ix.l2 + (s >= 32 ? 0 : 1 + uv + (f & 0x80 ? 1 + ix.l2 : 0));
    c->gqr[5] = 0x0C070C07u; c->gqr[6] = 0x07040704u; c->gqr[7] = 0x06060606u;
    return true;
}
#ifndef __SWITCH__
static bool cahaya_banding(CpuContext *c, void (*asli)(CpuContext *), void (*baru)(CpuContext *, const IndeksCahaya &), const IndeksCahaya &ix, const char *nama) {
    const bool cek = g_simCek;
    const uint32_t s = c->gpr[9] & 63;
    if (!cek || !(s >= 32 || (0x50105011u >> s & 1))) return false;
    static std::vector<uint8_t> a[2], b[2]; static uint64_t panggil, byte, beda, besar, lapor;
    constexpr size_t K = 48 << 10;
    uint8_t *p[2] = {g_nfsDasar + c->gpr[3], g_nfsDasar + c->gpr[4]};
    for (int k = 0; k < 2; k++) a[k].assign(p[k], p[k] + K);
    baru(c, ix);
    for (int k = 0; k < 2; k++) b[k].assign(p[k], p[k] + K);
    for (int k = 0; k < 2; k++) memcpy(p[k], a[k].data(), K);
    asli(c);
    for (int k = 0; k < 2; k++) for (size_t i = 0; i < K; i++) if (p[k][i] != a[k][i] || b[k][i] != a[k][i]) {
        byte++; const int d = abs(int(p[k][i]) - int(b[k][i]));
        if (d) { static std::map<std::string, int> m; if (m[nama + std::to_string(k * 4 + (i + (c->gpr[3] & 3)) % 4)]++ < 3) host_log("[beda] %s larik=%d komponen=%zu asli=%u baru=%u semula=%u", nama, k, i % 4, p[k][i], b[k][i], a[k][i]); beda++; besar = std::max<uint64_t>(besar, d); }
    }
    if (++panggil >= lapor) { lapor = panggil * 2; host_log("[cek] cahaya %s: %llu panggilan, %llu byte berubah, %llu beda, selisih terbesar %llu", nama, (unsigned long long)panggil, (unsigned long long)byte, (unsigned long long)beda, (unsigned long long)besar); }
    return true;
}
#else
#define cahaya_banding(...) false
#endif
ASLI(801733C8)
extern "C" void __wrap_func_801733C8(CpuContext *c) { IndeksCahaya ix;
    if (!cahaya_siap(c, ix)) return __real_func_801733C8(c);
    if (!cahaya_banding(c, __real_func_801733C8, cahaya_801733C8, ix, "POS16")) cahaya_801733C8(c, ix); }
ASLI(80173C44)
extern "C" void __wrap_func_80173C44(CpuContext *c) { IndeksCahaya ix;
    if (!cahaya_siap(c, ix)) return __real_func_80173C44(c);
    if (!cahaya_banding(c, __real_func_80173C44, cahaya_80173C44, ix, "Vinyl")) cahaya_80173C44(c, ix); }
ASLI(80174A8C)
extern "C" void __wrap_func_80174A8C(CpuContext *c) { IndeksCahaya ix;
    if (!cahaya_siap(c, ix)) return __real_func_80174A8C(c);
    if (!cahaya_banding(c, __real_func_80174A8C, cahaya_80174A8C, ix, "Ambient")) cahaya_80174A8C(c, ix); }
ASLI(80174568)
extern "C" void __wrap_func_80174568(CpuContext *c) { IndeksCahaya ix;
    if (!cahaya_siap(c, ix)) return __real_func_80174568(c);
    if (!cahaya_banding(c, __real_func_80174568, cahaya_80174568, ix, "Diffuse")) cahaya_80174568(c, ix); }
// eDataRender::Render mengirim titik satu per satu: tiap angka lewat satu panggilan GXPosition1x8, GXColor1x8, dst. (12% thread
// game). Di sini kelompok pitanya disamarkan menjadi satu display list; saat game "memanggilnya" semua pita ditulis sekaligus,
// byte demi byte sama dengan aslinya. Bedanya hanya susunan 2,8,10,20,22,26: aslinya dibaca dari byte yang salah (indeks 16 bit
// pada alamat ganjil dibulatkan ke bawah, bug game yang membuat rangka trailer kotak berwarna acak), di sini yang benar.
// eStripEntry (16 byte): 0 alamat, 8 jumlah titik, 12 susunan, 13 jenis, 14 besar display list. eDataRender: 8 pita, 40 jumlah.
constexpr uint32_t kPitaSamaran = 0x90000020u;   // alamat display list palsu, tidak pernah dibaca
static struct { uint32_t pita, jumlah, t0, a0; } g_kelompok;
static uint32_t g_formatVertex;                  // hasil vsModel: nomor format vertex kelompok ini
ASLI(8017A478)
extern "C" void __wrap_func_8017A478(CpuContext *c) { __real_func_8017A478(c); g_formatVertex = c->gpr[3]; }
template <class Tulis> static void pita_tulis(const Tulis &tulis) {
    uint8_t d[3 + 256 * 10 + 16];
    for (uint32_t i = 0, p = g_kelompok.pita; i < g_kelompok.jumlah; i++, p += 16) {
        const uint32_t t = i ? muat_i(p + 12) : g_kelompok.t0, a = i ? muat_i(p) : g_kelompok.a0;
        if (t >> 31) {
            d[0] = 0x40; p32_ke(d + 1, a); p32_ke(d + 5, t & 0xFFFF); tulis(d, 9);
            continue;
        }
        const uint32_t s = t >> 24, jenis = t >> 16 & 255, n = g_nfsDasar[p + 8], lw = 1 + (s >> 2 & 1), lu = 1 + (s >> 1 & 1);
        d[0] = uint8_t(0x98 | g_formatVertex); d[1] = 0; d[2] = uint8_t(n);
        const uint8_t *q = g_nfsDasar + a; uint8_t *o = d + 3;
        if (jenis == 2 || jenis == 22) {         // posisi, normal, warna, warna lagi, uv
            const uint32_t k = 2 + (s >> 4 & 1) + (s >> 3 & 1) + lw, masuk = k + lu, keluar = masuk + lw;
            for (uint32_t v = 0; v < n; v++, q += masuk, o += keluar) {
                uint64_t x; memcpy(&x, q, 8); memcpy(o, &x, 8);
                x >>= 8 * (k - lw); memcpy(o + k, &x, 8);
            }
        } else { const uint32_t b = n * (1 + (s >> 4 & 1) + lw + lu); memcpy(o, q, b); o += b; }   // posisi, warna, uv: apa adanya
        tulis(d, uint32_t(o - d));
    }
}
ASLI(804A7D7C)
extern "C" void __wrap_func_804A7D7C(CpuContext *c) {      // GXCallDisplayList
    if (c->gpr[3] != kPitaSamaran || !g_kelompok.pita) return __real_func_804A7D7C(c);
    const uint32_t gx = g32(c->gpr[2] - 21512);            // __GXData
    if (g32(gx + 1532)) game(c, 0x804A49E4);               // __GXSetDirtyState
    if (!g32(gx)) game(c, 0x804A4DA8);                    // __GXSendFlushPrim
    pita_tulis([](const uint8_t *d, uint32_t n) { nfs_fifo(d, n); });
}
static bool pita_bisa(uint32_t pita, uint32_t jumlah) {    // hanya susunan yang dikenal kode aslinya
    for (uint32_t i = 0; i < jumlah; i++, pita += 16) {
        const uint32_t t = muat_i(pita + 12), s = t >> 24, jenis = t >> 16 & 255;
        if (t >> 31) { if (!(t & 0xFFFF)) return false; }
        else if (s & 0x61 || !(jenis == 2 || jenis == 22 || ((jenis == 1 || jenis == 3 || jenis == 32) && !(s & 8)))) return false;
    }
    return true;
}
ASLI(801719D4)
extern "C" void __wrap_func_801719D4(CpuContext *c) {
    const uint32_t ini = c->gpr[3], pita = g32(ini + 8), jumlah = MemoryInline::Read16Slow(ini + 40);
    if (!jumlah || g32(ini + 36) || !pita_bisa(pita, jumlah)) return __real_func_801719D4(c);
#ifndef __SWITCH__
    const bool cek = g_simCek;
    if (cek && g_gxIsi < 12000) {   // bandingkan dengan byte FIFO dari kode asli
        const uint32_t awal = g_gxIsi;
        __real_func_801719D4(c);
        g_kelompok = {pita, jumlah, g32(pita + 12), g32(pita)};
        std::string b; bool salah = false;
        pita_tulis([&](const uint8_t *d, uint32_t n) { b.append((const char *)d, n); });
        for (uint32_t i = 0; i < jumlah; i++) { const uint32_t t = g32(pita + i * 16 + 12); salah |= !(t >> 31) && (0x04500504u >> (t >> 24 & 31) & 1); }
        g_kelompok.pita = 0;
        static uint64_t sama, beda, lewat, lapor;
        if (g_gxIsi <= awal || salah || g_gxIsi - awal < b.size()) lewat++;
        else if (memmem(g_gxTampung + awal, g_gxIsi - awal, b.data(), b.size())) sama++; else beda++;
        if (sama + beda >= lapor) { lapor = (sama + beda) * 2 + 1; host_log("[cek] pita: %llu kelompok sama, %llu beda, %llu dilewati", (unsigned long long)sama, (unsigned long long)beda, (unsigned long long)lewat); }
        return;
    }
#endif
    g_kelompok = {pita, jumlah, g32(pita + 12), g32(pita)};
    p32(pita, kPitaSamaran); p32(pita + 12, (g_kelompok.t0 & 0x7FFF0000u) | 0x80000020u);
    MemoryInline::Write16Slow(ini + 40, 1);
    __real_func_801719D4(c);
    p32(pita, g_kelompok.a0); p32(pita + 12, g_kelompok.t0);
    MemoryInline::Write16Slow(ini + 40, jumlah);
    g_kelompok.pita = 0;
}
// ---- fungsi kecil yang dipanggil ribuan kali per frame: isinya sama, tanpa penyimpanan register dan tulisan FIFO satu per satu ----
// Pembanding simulasi (perintah skrip "cek 1"): versi baru dan kode asli dijalankan dengan keadaan yang sama; hasil, memori, dan byte FIFO dicocokkan.
struct Daerah { uint32_t a, n; };
#ifndef __SWITCH__
template <class F> static bool banding(CpuContext *c, void (*asli)(CpuContext *), const F &baru, const char *nama, bool hasil, std::initializer_list<Daerah> daerah) {
    const bool cek = g_simCek;
    if (!cek || g_gxIsi > 28000) return false;
    struct Hitung { uint64_t sama = 0, beda = 0, lapor = 0; }; static std::map<std::string, Hitung> semua; Hitung &h = semua[nama];
    static bool dalam; if (dalam) return false; dalam = true;
    std::vector<std::string> awal, b1; const uint32_t f0 = g_gxIsi; const CpuContext simpan = *c;
    for (const Daerah &d : daerah) awal.emplace_back((char *)g_nfsDasar + d.a, d.n);
    baru(c);
    const uint32_t r1 = c->gpr[3]; const std::string s1((char *)g_gxTampung + f0, g_gxIsi - f0);
    for (const Daerah &d : daerah) b1.emplace_back((char *)g_nfsDasar + d.a, d.n);
    size_t k = daerah.size(); for (auto d = daerah.end(); d != daerah.begin();) { --d; --k; memcpy(g_nfsDasar + d->a, awal[k].data(), d->n); }
    *c = simpan; g_gxIsi = f0;
    asli(c);
    bool sama = (!hasil || c->gpr[3] == r1) && s1 == std::string((char *)g_gxTampung + f0, g_gxIsi - f0);
    k = 0; for (const Daerah &d : daerah) sama &= !memcmp(b1[k++].data(), g_nfsDasar + d.a, d.n);
    (sama ? h.sama : h.beda)++;
    if (!sama && h.beda < 4) host_log("[beda] %s hasil %08X/%08X fifo %zu/%u", nama, r1, c->gpr[3], s1.size(), g_gxIsi - f0);
    if (h.sama + h.beda >= h.lapor) { h.lapor = (h.sama + h.beda) * 4 + 1; host_log("[cek] %s: %llu sama, %llu beda", nama, (unsigned long long)h.sama, (unsigned long long)h.beda); }
    dalam = false;
    return true;
}
#else
#define banding(...) false
#endif
// Alamat di luar RAM (locked cache, register) tidak boleh dibaca langsung: kode asli yang menanganinya.
template <class... A> SISIP bool di_ram(A... a) { return (nfs_ram(a) && ...); }
typedef float v4 __attribute__((ext_vector_type(4)));
typedef uint32_t u4 __attribute__((ext_vector_type(4)));
#ifdef __aarch64__
SISIP v4 muat4(uint32_t a) { return (v4)vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(g_nfsDasar + a))); }
SISIP void simpan4(uint32_t a, v4 v) { vst1q_u8(g_nfsDasar + a, vrev32q_u8(vreinterpretq_u8_f32((float32x4_t)v))); }
SISIP v4 fma4(v4 a, v4 b, v4 c) { return (v4)vfmaq_f32((float32x4_t)c, (float32x4_t)a, (float32x4_t)b); }
#else
SISIP v4 muat4(uint32_t a) { return v4{muat_f(a), muat_f(a + 4), muat_f(a + 8), muat_f(a + 12)}; }
SISIP void simpan4(uint32_t a, v4 v) { for (int i = 0; i < 4; i++) p32_ke(g_nfsDasar + a + 4 * i, ke_i(v[i])); }
SISIP v4 fma4(v4 a, v4 b, v4 c) { v4 r; for (int i = 0; i < 4; i++) r[i] = fma1(a[i], b[i], c[i]); return r; }
#endif
SISIP void simpan_i(uint32_t a, uint32_t v) { p32_ke(g_nfsDasar + a, v); }
SISIP void simpan_f(uint32_t a, float v) { simpan_i(a, ke_i(v)); }

static void crc_cepat(CpuContext *c) {                     // bCalculateCrc32(data, panjang, awal): tabel game, 8 byte sekaligus
    static uint32_t T[8][256];
    if (!T[0][1]) {
        for (int i = 0; i < 256; i++) T[0][i] = muat_i(0x80553218u + 4 * i);   // bCrcTable
        for (int k = 1; k < 8; k++) for (int i = 0; i < 256; i++) T[k][i] = T[k - 1][i] << 8 ^ T[0][T[k - 1][i] >> 24];
    }
    const uint8_t *p = g_nfsDasar + c->gpr[3]; int32_t n = int32_t(c->gpr[4]); uint32_t x = c->gpr[5];
    int32_t sisa = n;
    for (; sisa >= 8; sisa -= 8, p += 8) {
        uint32_t a, b; memcpy(&a, p, 4); memcpy(&b, p + 4, 4); a = __builtin_bswap32(a) ^ x; b = __builtin_bswap32(b);
        x = T[7][a >> 24] ^ T[6][a >> 16 & 255] ^ T[5][a >> 8 & 255] ^ T[4][a & 255] ^ T[3][b >> 24] ^ T[2][b >> 16 & 255] ^ T[1][b >> 8 & 255] ^ T[0][b & 255];
    }
    for (; sisa > 0; sisa--) x = x << 8 ^ T[0][x >> 24 ^ *p++];
    for (; n > 0; n >>= 8) x = x << 8 ^ T[0][x >> 24 ^ (n & 255)];
    c->gpr[3] = ~x;
}
ASLI(80080D10)
extern "C" void __wrap_func_80080D10(CpuContext *c) {
    if (int32_t(c->gpr[4]) < 0 || !nfs_ram(c->gpr[3])) return __real_func_80080D10(c);
    if (!banding(c, __real_func_80080D10, crc_cepat, "crc", true, {})) crc_cepat(c);
}
static void kali44(CpuContext *c) {                        // PSMTX44Concat(a, b, ke)
    const uint32_t a = c->gpr[3], b = c->gpr[4], ke = c->gpr[5];
    const v4 b0 = muat4(b), b1 = muat4(b + 16), b2 = muat4(b + 32), b3 = muat4(b + 48);
    const v4 A[4] = {muat4(a), muat4(a + 16), muat4(a + 32), muat4(a + 48)};
    for (int i = 0; i < 4; i++) simpan4(ke + 16 * i, fma4(b3, A[i].wwww, fma4(b2, A[i].zzzz, fma4(b1, A[i].yyyy, b0 * A[i].xxxx))));
}
ASLI(804FC90C)
extern "C" void __wrap_func_804FC90C(CpuContext *c) { if (!di_ram(c->gpr[3], c->gpr[4], c->gpr[5])) return __real_func_804FC90C(c); if (!banding(c, __real_func_804FC90C, kali44, "PSMTX44Concat", false, {{c->gpr[5], 64}})) kali44(c); }
static void kali34(CpuContext *c) {                        // PSMTXConcat(a, b, ke)
    const uint32_t a = c->gpr[3], b = c->gpr[4], ke = c->gpr[5];
    const v4 b0 = muat4(b), b1 = muat4(b + 16), b2 = muat4(b + 32), satu = {0, 0, 0, 1};
    const v4 A[3] = {muat4(a), muat4(a + 16), muat4(a + 32)};
    for (int i = 0; i < 3; i++) {
        const v4 r = fma4(b2, A[i].zzzz, fma4(b1, A[i].yyyy, b0 * A[i].xxxx)), s = fma4(satu, A[i].wwww, r);
        simpan4(ke + 16 * i, v4{r.x, r.y, s.z, s.w});
    }
}
ASLI(804FBF4C)
extern "C" void __wrap_func_804FBF4C(CpuContext *c) { if (!di_ram(c->gpr[3], c->gpr[4], c->gpr[5])) return __real_func_804FBF4C(c); if (!banding(c, __real_func_804FBF4C, kali34, "PSMTXConcat", false, {{c->gpr[5], 48}})) kali34(c); }
static void kali_vektor(CpuContext *c) {                   // eMulVector(ke, matriks, bVector3)
    const uint32_t ke = c->gpr[3], m = c->gpr[4], v = c->gpr[5];
    const float x = muat_f(v), y = muat_f(v + 4), z = muat_f(v + 8);
    const v4 satu = {1, 1, 1, 1}, r = fma4(muat4(m + 48), satu, fma4(muat4(m + 32), (v4)z, fma4(muat4(m + 16), (v4)y, muat4(m) * x)));
    simpan_f(ke, r.x); simpan_f(ke + 4, r.y); simpan_f(ke + 8, r.z);
}
ASLI(80175FB4)
extern "C" void __wrap_func_80175FB4(CpuContext *c) { if (!di_ram(c->gpr[3], c->gpr[4], c->gpr[5])) return __real_func_80175FB4(c); if (!banding(c, __real_func_80175FB4, kali_vektor, "eMulVector", false, {{c->gpr[3], 12}})) kali_vektor(c); }
SISIP void kotak_putar(uint32_t m, float *lo, float *hi) { // TransformBound: kotak batas sesudah matriks
    float a[3], b[3];
    for (int j = 0; j < 3; j++) a[j] = b[j] = muat_f(m + 48 + 4 * j);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
        const float t = muat_f(m + 16 * i + 4 * j), p = t * lo[i], q = t * hi[i];
        if (p < q) { a[j] += p; b[j] += q; } else { a[j] += q; b[j] += p; }
    }
    memcpy(lo, a, 12); memcpy(hi, b, 12);
}
static void batas_putar(CpuContext *c) {
    float lo[3], hi[3]; const uint32_t a = c->gpr[4], b = c->gpr[5];
    for (int i = 0; i < 3; i++) { lo[i] = muat_f(a + 4 * i); hi[i] = muat_f(b + 4 * i); }
    kotak_putar(c->gpr[3], lo, hi);
    for (int i = 0; i < 3; i++) { simpan_f(a + 4 * i, lo[i]); simpan_f(b + 4 * i, hi[i]); }
}
ASLI(8017BAD8)
extern "C" void __wrap_func_8017BAD8(CpuContext *c) { if (!di_ram(c->gpr[3], c->gpr[4], c->gpr[5])) return __real_func_8017BAD8(c); if (!banding(c, __real_func_8017BAD8, batas_putar, "TransformBound", false, {{c->gpr[4], 12}, {c->gpr[5], 12}})) batas_putar(c); }
static void terlihat(CpuContext *c) {                      // eViewPlatInterface::GetVisibleStateSB(min, max, matriks): 0 di luar, 1 sebagian, 2 penuh
    const uint32_t ini = c->gpr[3], a = c->gpr[4], b = c->gpr[5], m = c->gpr[6];
    if (!a || !b) { c->gpr[3] = 0; return; }
    float lo[3], hi[3], t[3], e[3];
    for (int i = 0; i < 3; i++) { lo[i] = muat_f(a + 4 * i); hi[i] = muat_f(b + 4 * i); }
    if (m) kotak_putar(m, lo, hi);
    const float setengah = muat_f(c->gpr[2] - 28032), nol = muat_f(c->gpr[2] - 28028);
    for (int i = 0; i < 3; i++) { t[i] = setengah * (lo[i] + hi[i]); e[i] = hi[i] - t[i]; }
    uint32_t bidang = muat_i(ini) + 276, sebagian = 0;
    for (int i = 0; i < 6; i++, bidang += 16) {
        const v4 p = muat4(bidang);
        const float jarak = p.w + fma1(t[2], p.z, fma1(t[0], p.x, t[1] * p.y));
        const float lebar = fma1(e[2], __builtin_fabsf(p.z), fma1(e[0], __builtin_fabsf(p.x), e[1] * __builtin_fabsf(p.y)));
        if (jarak + lebar < nol) { c->gpr[3] = 0; return; }
        if (jarak - lebar < nol) sebagian = 1;
    }
    c->gpr[3] = sebagian ? 1 : 2;
}
ASLI(8017BBDC)
extern "C" void __wrap_func_8017BBDC(CpuContext *c) { if ((c->gpr[4] && !di_ram(c->gpr[4])) || (c->gpr[5] && !di_ram(c->gpr[5])) || (c->gpr[6] && !di_ram(c->gpr[6]))) return __real_func_8017BBDC(c); if (!banding(c, __real_func_8017BBDC, terlihat, "GetVisibleStateSB", true, {})) terlihat(c); }

// GX: isi matriks di RAM sudah berurutan seperti di FIFO
SISIP void xf_kirim(uint32_t kepala, uint32_t dari, uint32_t n) { uint8_t d[5 + 48]; d[0] = 0x10; p32_ke(d + 1, kepala); memcpy(d + 5, g_nfsDasar + dari, n); nfs_fifo(d, 5 + n); }
static void muat_posisi(CpuContext *c) { xf_kirim(c->gpr[4] << 2 | 0xB0000u, c->gpr[3], 48); }
ASLI(804A7EE4)
extern "C" void __wrap_func_804A7EE4(CpuContext *c) { if (!di_ram(c->gpr[3])) return __real_func_804A7EE4(c); if (!banding(c, __real_func_804A7EE4, muat_posisi, "GXLoadPosMtxImm", false, {})) muat_posisi(c); }
static void muat_koordinat(CpuContext *c) {
    const uint32_t id = c->gpr[4], n = c->gpr[5] == 1 ? 8 : 12;
    xf_kirim((id < 64 ? id << 2 : ((id - 64) << 2) + 1280) | (n - 1) << 16, c->gpr[3], c->gpr[5] == 0 ? 48 : 32);
}
ASLI(804A7FAC)
extern "C" void __wrap_func_804A7FAC(CpuContext *c) { if (!di_ram(c->gpr[3])) return __real_func_804A7FAC(c);
    if (c->gpr[5] > 1) return __real_func_804A7FAC(c);
    if (!banding(c, __real_func_804A7FAC, muat_koordinat, "GXLoadTexMtxImm", false, {})) muat_koordinat(c);
}
static void muat_normal(CpuContext *c) {
    const uint32_t m = c->gpr[3], k = (c->gpr[4] * 3 + 1024) | 0x80000u; uint8_t d[41]; d[0] = 0x10; p32_ke(d + 1, k);
    for (int i = 0; i < 3; i++) memcpy(d + 5 + 12 * i, g_nfsDasar + m + 16 * i, 12);
    nfs_fifo(d, 41);
}
ASLI(804A7F34)
extern "C" void __wrap_func_804A7F34(CpuContext *c) { if (!di_ram(c->gpr[3])) return __real_func_804A7F34(c); if (!banding(c, __real_func_804A7F34, muat_normal, "GXLoadNrmMtxImm", false, {})) muat_normal(c); }
static void muat_tekstur(CpuContext *c) {                  // GXLoadTexObjPreLoaded(obj, daerah, map) untuk tekstur tanpa palet
    const uint32_t o = c->gpr[3], r = c->gpr[4], map = c->gpr[5], gx = muat_i(c->gpr[2] - 21512);
    const uint8_t *id = g_nfsDasar + c->gpr[13] - 18368 + map;   // GXTexMode0Ids, Mode1, Image0..3: berjarak 8 byte
    const uint32_t ke[6] = {o, o + 4, o + 8, r, r + 4, o + 12};
    uint8_t d[30]; uint32_t v[6];
    for (int i = 0; i < 6; i++) {
        v[i] = (muat_i(ke[i]) & 0xFFFFFFu) | uint32_t(id[8 * i]) << 24;
        d[5 * i] = 0x61; p32_ke(d + 5 * i + 1, v[i]);
    }
    for (int i = 0; i < 6; i++) simpan_i(ke[i], v[i]);
    nfs_fifo(d, 30);
    simpan_i(gx + 1380 + 4 * map, v[2]); simpan_i(gx + 1412 + 4 * map, v[0]);
    simpan_i(gx + 1532, muat_i(gx + 1532) | 1);
    g_nfsDasar[gx + 2] = g_nfsDasar[gx + 3] = 0;
}
ASLI(804A61B0)
extern "C" void __wrap_func_804A61B0(CpuContext *c) { if (!di_ram(c->gpr[3], c->gpr[4])) return __real_func_804A61B0(c);
    if (!(g_nfsDasar[c->gpr[3] + 31] & 2)) return __real_func_804A61B0(c);
    if (!banding(c, __real_func_804A61B0, muat_tekstur, "GXLoadTexObjPreLoaded", false, {{c->gpr[3], 32}, {c->gpr[4], 16}, {muat_i(c->gpr[2] - 21512), 1600}})) muat_tekstur(c);
}
static void su_reg(uint32_t gx, uint32_t map, uint32_t koord) {   // __SetSURegs
    const uint32_t a = muat_i(gx + 1380 + 4 * map), m = muat_i(gx + 1412 + 4 * map);
    const uint32_t s = (muat_i(gx + 264 + 4 * koord) & 0xFFFE0000u) | (a & 0x3FF) | uint32_t((m & 3) == 1) << 16;
    const uint32_t t = (muat_i(gx + 296 + 4 * koord) & 0xFFFE0000u) | (a >> 10 & 0x3FF) | uint32_t((m >> 2 & 3) == 1) << 16;
    simpan_i(gx + 264 + 4 * koord, s); simpan_i(gx + 296 + 4 * koord, t);
    uint8_t d[10]; d[0] = d[5] = 0x61; p32_ke(d + 1, s); p32_ke(d + 6, t); nfs_fifo(d, 10);
    g_nfsDasar[gx + 2] = g_nfsDasar[gx + 3] = 0;
}
static void su_semua(CpuContext *c) {                      // __GXSetSUTexRegs
    const uint32_t gx = muat_i(c->gpr[2] - 21512), manual = muat_i(gx + 1508);
    if (manual == 255) return;
    const uint32_t mode = muat_i(gx + 596), tahap = (mode >> 10 & 15) + 1, ind = mode >> 16 & 7, rujuk = muat_i(gx + 368), pakai = muat_i(gx + 1512);
    for (uint32_t i = 0; i < ind; i++) {
        uint32_t map = 0, koord = 0;
        static uint32_t sisaMap, sisaKoord;                // register asli mempertahankan nilai terakhir untuk i > 3 (tidak pernah terjadi)
        if (i < 4) { map = rujuk >> (6 * i) & 7; koord = rujuk >> (6 * i + 3) & 7; sisaMap = map; sisaKoord = koord; } else { map = sisaMap; koord = sisaKoord; }
        if (!(manual >> koord & 1)) su_reg(gx, map, koord);
    }
    for (uint32_t i = 0; i < tahap; i++) {
        const uint32_t map = muat_i(gx + 1444 + 4 * i) & ~0x100u, koord = muat_i(gx + 336 + (i >> 1) * 4) >> (i & 1 ? 15 : 3) & 7;
        if (map != 255 && !(manual >> koord & 1) && (pakai >> i & 1)) su_reg(gx, map, koord);
    }
}
ASLI(804A65F8)
extern "C" void __wrap_func_804A65F8(CpuContext *c) { if (!banding(c, __real_func_804A65F8, su_semua, "__GXSetSUTexRegs", false, {{muat_i(c->gpr[2] - 21512), 1600}})) su_semua(c); }
ASLI(8030F6B8)
extern "C" void __wrap_func_8030F6B8(CpuContext *c) {      // eResetChannelSwaps(paksa): hampir selalu tidak ada yang perlu dikembalikan
    static const uint8_t nol[16] = {};
    if (c->gpr[3] || memcmp(g_nfsDasar + 0x80624A08u, nol, 16)) return __real_func_8030F6B8(c);   // gTevStageSwapMode
    memcpy(g_nfsDasar + c->gpr[13] - 11232, nol, 8);       // gTexMapSwapMode
}
#include "gx_asli.inc"
#define GX_ASLI(asli, fungsi, nama) { if (!banding(c, asli, fungsi, nama, false, {{gx_data(c), 1600}})) fungsi(c); }
ASLI(804A49E4)
extern "C" void __wrap_func_804A49E4(CpuContext *c) GX_ASLI(__real_func_804A49E4, gx_kotor, "__GXSetDirtyState")
ASLI(804A3EB4)
extern "C" void __wrap_func_804A3EB4(CpuContext *c) GX_ASLI(__real_func_804A3EB4, gx_larik, "GXSetArray")
ASLI(804A749C)
extern "C" void __wrap_func_804A749C(CpuContext *c) GX_ASLI(__real_func_804A749C, gx_urutan, "GXSetTevOrder")
ASLI(804A70B0)
extern "C" void __wrap_func_804A70B0(CpuContext *c) GX_ASLI(__real_func_804A70B0, gx_operasi<384>, "GXSetTevColorOp")
ASLI(804A7108)
extern "C" void __wrap_func_804A7108(CpuContext *c) GX_ASLI(__real_func_804A7108, gx_operasi<448>, "GXSetTevAlphaOp")
ASLI(804A365C)
extern "C" void __wrap_func_804A365C(CpuContext *c) GX_ASLI(__real_func_804A365C, gx_susunan, "GXSetVtxDesc")
ASLI(804A3F04)
extern "C" void __wrap_func_804A3F04(CpuContext *c) GX_ASLI(__real_func_804A3F04, gx_koordinat, "GXSetTexCoordGen2")
ASLI(804A5C68)
extern "C" void __wrap_func_804A5C68(CpuContext *c) GX_ASLI(__real_func_804A5C68, gx_kanal, "GXSetChanCtrl")
ASLI(804A6314)
extern "C" void __wrap_func_804A6314(CpuContext *c) {      // GXLoadTexObj(obj, map)
    const uint32_t map = c->gpr[4];
    if (!di_ram(c->gpr[3]) || muat_i(gx_data(c) + 1304) != 0x804A18E8 || map > 7) return __real_func_804A6314(c);
    c->gpr[4] = gx_daerah(c, c->gpr[3], map); c->gpr[5] = map;
#ifndef __SWITCH__
    if (g_simCek) { const uint32_t r = game(c, 0x804A18E8, c->gpr[3], map); if (r != c->gpr[4]) host_log("[beda] daerah tekstur %X %X", r, c->gpr[4]); }
#endif
    __wrap_func_804A61B0(c);                               // GXLoadTexObjPreLoaded
}
// Film VP6
#include "film.inc"
#define VP6(asli, fungsi, nama, syarat, hasil) { \
        if (!(syarat) || !di_ram(c->gpr[3], c->gpr[4])) return asli(c); \
        if (!banding(c, asli, fungsi, nama, false, {hasil})) fungsi(c); \
    }
#define PETAK(r, l) Daerah{c->gpr[r], uint32_t(std::min<uint32_t>(c->gpr[l] * 7 + 8, 1 << 16))}
#define BLOK(r) Daerah{c->gpr[r], 128}
ASLI(804444D8)
extern "C" void __wrap_func_804444D8(CpuContext *c) VP6(__real_func_804444D8, vp6_inter, "ScalarReconInter", gqr_u8(c->gqr[2]) && gqr_s16(c->gqr[5]) && di_ram(c->gpr[5], c->gpr[6]), PETAK(4, 7))
ASLI(80444534)
extern "C" void __wrap_func_80444534(CpuContext *c) VP6(__real_func_80444534, vp6_blok, "ReconBlock", gqr_u8(c->gqr[2]) && gqr_s16(c->gqr[5]) && nfs_ram(c->gpr[5]), PETAK(5, 6))
ASLI(80444484)
extern "C" void __wrap_func_80444484(CpuContext *c) VP6(__real_func_80444484, vp6_intra, "ScalarReconIntra", gqr_u8(c->gqr[2]) && gqr_s16(c->gqr[5]) && nfs_ram(c->gpr[5]), PETAK(4, 6))
ASLI(804445D0)
extern "C" void __wrap_func_804445D0(CpuContext *c) VP6(__real_func_804445D0, vp6_buka, "UnpackBlock", gqr_u8(c->gqr[2]) && gqr_16(c->gqr[5]), BLOK(4))
ASLI(80444608)
extern "C" void __wrap_func_80444608(CpuContext *c) VP6(__real_func_80444608, vp6_bil1, "FilterBlock1dBil", gqr_u8(c->gqr[2]) && gqr_bagi(c->gqr[6]) && nfs_ram(c->gpr[7]), BLOK(4))
ASLI(8044468C)
extern "C" void __wrap_func_8044468C(CpuContext *c) VP6(__real_func_8044468C, vp6_bil2, "FilterBlock2dBil", gqr_u8(c->gqr[2]) && gqr_16(c->gqr[3]) && gqr_bagi(c->gqr[6]) && di_ram(c->gpr[6], c->gpr[7]), BLOK(4))
ASLI(80444590)
extern "C" void __wrap_func_80444590(CpuContext *c) VP6(__real_func_80444590, vp6_idct1, "IDct1", nfs_ram(c->gpr[5]), BLOK(5))
ASLI(8044BB4C)
extern "C" void __wrap_func_8044BB4C(CpuContext *c) VP6(__real_func_8044BB4C, vp6_idct<64>, "IDctSlow", nfs_ram(c->gpr[5]), BLOK(5))
ASLI(8044BFFC)
extern "C" void __wrap_func_8044BFFC(CpuContext *c) VP6(__real_func_8044BFFC, vp6_idct<10>, "IDct10", nfs_ram(c->gpr[5]), BLOK(5))
ASLI(80442C90)
extern "C" void __wrap_func_80442C90(CpuContext *c) {      // VP6_DecodeBlock
    const uint32_t f = c->gpr[3], b = c->gpr[6];
    if (!nfs_ram(f) || !gqr_u8(c->gqr[2]) || !gqr_s16(c->gqr[5]) || !di_ram(muat_i(f + 4), muat_i(f + 188), muat_i(f + 192), muat_i(f + 196), muat_i(f + 316), muat_i(f + 408), muat_i(f + 580), muat_i(f + 588), muat_i(f + 596), muat_i(f + 628), muat_i(f + 648))) return __real_func_80442C90(c);
    if (!banding(c, __real_func_80442C90, vp6_blok_baca, "VP6_DecodeBlock", false, {{f, 17732}, {muat_i(f + 4) + 128 * b, 128}, {muat_i(f + 188), 16}, {muat_i(f + 192), 16}, {muat_i(f + 196), 16},
        {muat_i(f + 628), 128}, {muat_i(f + 648), 128}, {muat_i(f + 580) + muat_i(f + 112), muat_i(f + 116) * 7 + 8}})) vp6_blok_baca(c);
}
// memcpy dan pengisi memori game menyalin byte demi byte; urutan aslinya (maju bila asal >= tujuan) sama dengan memmove
SISIP bool wilayah(uint32_t a, uint32_t n) { return n < 0x4000000 && di_ram(a, a + n); }
static void salin(CpuContext *c) { memmove(g_nfsDasar + c->gpr[3], g_nfsDasar + c->gpr[4], c->gpr[5]); }
static void isi(CpuContext *c) { memset(g_nfsDasar + c->gpr[3], int(c->gpr[4] & 255), c->gpr[5]); }
ASLI(80004338)
extern "C" void __wrap_func_80004338(CpuContext *c) {
    if (!wilayah(c->gpr[3], c->gpr[5]) || !wilayah(c->gpr[4], c->gpr[5])) return __real_func_80004338(c);
    if (!banding(c, __real_func_80004338, salin, "memcpy", true, {{c->gpr[3], c->gpr[5]}})) salin(c);
}
ASLI(8000443C)
extern "C" void __wrap_func_8000443C(CpuContext *c) {
    if (!wilayah(c->gpr[3], c->gpr[5])) return __real_func_8000443C(c);
    if (!banding(c, __real_func_8000443C, isi, "memset", true, {{c->gpr[3], c->gpr[5]}})) isi(c);
}
ASLI(80004388)
extern "C" void __wrap_func_80004388(CpuContext *c) {      // __fill_mem
    if (!wilayah(c->gpr[3], c->gpr[5])) return __real_func_80004388(c);
    if (!banding(c, __real_func_80004388, isi, "__fill_mem", false, {{c->gpr[3], c->gpr[5]}})) isi(c);
}
ASLI(80082EF0)
extern "C" void __wrap_func_80082EF0(CpuContext *c) {      // bMemSet
    if (!wilayah(c->gpr[3], c->gpr[5])) return __real_func_80082EF0(c);
    if (!banding(c, __real_func_80082EF0, isi, "bMemSet", false, {{c->gpr[3], c->gpr[5]}})) isi(c);
}
ASLI(80082E58)
extern "C" void __wrap_func_80082E58(CpuContext *c) {      // bMemCpy: selalu maju, jadi yang menimpa asalnya sendiri tetap memakai kode asli
    const uint32_t ke = c->gpr[3], dari = c->gpr[4], n = c->gpr[5];
    if (!wilayah(ke, n) || !wilayah(dari, n) || (ke < dari + n && dari < ke + n)) return __real_func_80082E58(c);
    if (!banding(c, __real_func_80082E58, salin, "bMemCpy", false, {{ke, n}})) salin(c);
}
template <int N> static void salin_matriks(CpuContext *c) { memmove(g_nfsDasar + c->gpr[4], g_nfsDasar + c->gpr[3], N); }
ASLI(804FC8C8)
extern "C" void __wrap_func_804FC8C8(CpuContext *c) { if (!di_ram(c->gpr[3], c->gpr[4]) || (c->gpr[4] - c->gpr[3] + 63 < 127 && c->gpr[3] != c->gpr[4])) return __real_func_804FC8C8(c); if (!banding(c, __real_func_804FC8C8, salin_matriks<64>, "PSMTX44Copy", false, {{c->gpr[4], 64}})) salin_matriks<64>(c); }
ASLI(804FBF18)
extern "C" void __wrap_func_804FBF18(CpuContext *c) { if (!di_ram(c->gpr[3], c->gpr[4]) || (c->gpr[4] - c->gpr[3] + 47 < 95 && c->gpr[3] != c->gpr[4])) return __real_func_804FBF18(c); if (!banding(c, __real_func_804FBF18, salin_matriks<48>, "PSMTXCopy", false, {{c->gpr[4], 48}})) salin_matriks<48>(c); }
static void ke_gx34(CpuContext *c) {                       // eConvertToGX34(ke, matriks): dibalik baris dan kolomnya
    uint32_t v[12]; const uint8_t *a = g_nfsDasar + c->gpr[4];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) memcpy(&v[i * 4 + j], a + 16 * j + 4 * i, 4);
    memcpy(g_nfsDasar + c->gpr[3], v, 48);
}
ASLI(80176B9C)
extern "C" void __wrap_func_80176B9C(CpuContext *c) { if (!di_ram(c->gpr[3], c->gpr[4]) || c->gpr[3] - c->gpr[4] + 47 < 111) return __real_func_80176B9C(c); if (!banding(c, __real_func_80176B9C, ke_gx34, "eConvertToGX34", false, {{c->gpr[3], 48}})) ke_gx34(c); }
