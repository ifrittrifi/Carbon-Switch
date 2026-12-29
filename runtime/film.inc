// Dekoder film VP6: fungsi piksel yang dipanggil ribuan kali per frame, ditulis langsung dengan hitungan bilangan bulat.
// Hasilnya sama persis dengan kode asli (paired single dan GQR); disertakan oleh cepat.inc, tempat pembungkusnya.
typedef uint8_t u8x8 __attribute__((ext_vector_type(8)));
typedef uint16_t u16x8 __attribute__((ext_vector_type(8)));
typedef int16_t s16x8 __attribute__((ext_vector_type(8)));
typedef int32_t s32x8 __attribute__((ext_vector_type(8)));
template <class T> SISIP T muat8(const uint8_t *p) { T v; memcpy(&v, p, sizeof v); return v; }
SISIP u16x8 tukar16(u16x8 v) { return v << 8 | v >> 8; }
SISIP u16x8 lebar(const uint8_t *p) { return __builtin_convertvector(muat8<u8x8>(p), u16x8); }
SISIP s16x8 sisa(const uint8_t *p) { return (s16x8)tukar16(muat8<u16x8>(p)); }
SISIP void simpan16(uint8_t *p, u16x8 v) { v = tukar16(v); memcpy(p, &v, 16); }
#ifdef __aarch64__
SISIP void simpan8(uint8_t *p, s16x8 v) { vst1_u8(p, vqmovun_s16((int16x8_t)v)); }                        // dibatasi 0..255
SISIP s16x8 tambah(s16x8 a, s16x8 b) { return (s16x8)vqaddq_s16((int16x8_t)a, (int16x8_t)b); }            // jenuh di 16 bit
#else
SISIP void simpan8(uint8_t *p, s16x8 v) { for (int i = 0; i < 8; i++) p[i] = uint8_t(std::min(std::max<int>(v[i], 0), 255)); }
SISIP s16x8 tambah(s16x8 a, s16x8 b) { for (int i = 0; i < 8; i++) a[i] = int16_t(std::min(std::max(a[i] + b[i], -32768), 32767)); return a; }
#endif
// GQR yang dipasang game: 2 = u8, 3/5 = 16 bit, 6 = 16 bit dibagi 128. Selain itu kode asli yang bekerja.
SISIP bool gqr_u8(uint32_t g) { return (g & 0x3F073F07) == 0x00040004; }
SISIP bool gqr_s16(uint32_t g) { return (g & 0x3F073F07) == 0x00070007; }
SISIP bool gqr_16(uint32_t g) { return (g & 0x3F053F05) == 0x00050005; }
SISIP bool gqr_bagi(uint32_t g) { return (g & 0x3F05) == 0x3905; }

static void vp6_inter(CpuContext *c) {                         // ScalarReconInter: rujukan + sisa
    uint8_t *D = g_nfsDasar, *ke = D + c->gpr[4]; const uint8_t *dari = D + c->gpr[5], *s = D + c->gpr[6]; const int32_t langkah = c->gpr[7];
    for (int i = 0; i < 8; i++, ke += langkah, dari += langkah, s += 16) simpan8(ke, tambah((s16x8)lebar(dari), sisa(s)));
}
static void vp6_blok(CpuContext *c) {                          // ReconBlock: prediksi 16 bit + sisa
    uint8_t *D = g_nfsDasar, *ke = D + c->gpr[5]; const uint8_t *a = D + c->gpr[3], *b = D + c->gpr[4]; const int32_t langkah = c->gpr[6];
    for (int i = 0; i < 8; i++, ke += langkah, a += 16, b += 16) simpan8(ke, tambah(sisa(a), sisa(b)));
}
static void vp6_intra(CpuContext *c) {                         // ScalarReconIntra: sisa + 128
    uint8_t *D = g_nfsDasar, *ke = D + c->gpr[4]; const uint8_t *s = D + c->gpr[5]; const int32_t langkah = c->gpr[6];
    for (int i = 0; i < 8; i++, ke += langkah, s += 16) simpan8(ke, tambah(sisa(s), (s16x8)128));
}
static void vp6_buka(CpuContext *c) {                          // UnpackBlock: 8 bit menjadi 16 bit
    uint8_t *D = g_nfsDasar, *ke = D + c->gpr[4]; const uint8_t *a = D + c->gpr[3]; const int32_t langkah = c->gpr[5];
    for (int i = 0; i < 8; i++, ke += 16, a += langkah) simpan16(ke, lebar(a));
}
SISIP u16x8 bilinear(u16x8 a, u16x8 b, uint32_t f0, uint32_t f1) { return (a * (u16x8)uint16_t(f0) + b * (u16x8)uint16_t(f1) + (u16x8)64) >> 7; }
static void vp6_bil1(CpuContext *c) {                          // FilterBlock1dBil(asal, hasil, langkah, jarak, filter)
    uint8_t *D = g_nfsDasar, *ke = D + c->gpr[4]; const uint8_t *a = D + c->gpr[3], *b = a + int32_t(c->gpr[6]), *f = D + c->gpr[7]; const int32_t langkah = c->gpr[5];
    for (int i = 0; i < 8; i++, ke += 16, a += langkah, b += langkah) simpan16(ke, bilinear(lebar(a), lebar(b), f[3], f[7]));
}
static void vp6_bil2(CpuContext *c) {                          // FilterBlock2dBil(asal, hasil, langkah, filterX, filterY)
    uint8_t *D = g_nfsDasar, *ke = D + c->gpr[4]; const uint8_t *a = D + c->gpr[3], *fx = D + c->gpr[6], *fy = D + c->gpr[7]; const int32_t langkah = c->gpr[5];
    u16x8 lalu = bilinear(lebar(a), lebar(a + 1), fx[3], fx[7]);
    for (int i = 0; i < 8; i++, ke += 16) {
        a += langkah;
        const u16x8 kini = bilinear(lebar(a), lebar(a + 1), fx[3], fx[7]);
        simpan16(ke, bilinear(lalu, kini, fy[3], fy[7]));
        lalu = kini;
    }
}
typedef uint32_t u32x8 __attribute__((ext_vector_type(8)));
SISIP s32x8 k16(s32x8 a, int32_t k) { return (s32x8)((u32x8)a * (u32x8)uint32_t(k)) >> 16; }
SISIP void idct_1d(s32x8 *x) {
    constexpr int32_t C1 = 64277, C2 = 60547, C3 = 54491, C4 = 46341, C5 = 36410, C6 = 25080, C7 = 12785;
    const s32x8 A = k16(x[1], C1) + k16(x[7], C7), B = k16(x[1], C7) - k16(x[7], C1), C = k16(x[3], C3) + k16(x[5], C5), Q = k16(x[5], C3) - k16(x[3], C5);
    const s32x8 Ad = k16(A - C, C4), Bd = k16(B - Q, C4), Cd = A + C, Dd = B + Q;
    const s32x8 E = k16(x[0] + x[4], C4), F = k16(x[0] - x[4], C4), G = k16(x[2], C2) + k16(x[6], C6), H = k16(x[2], C6) - k16(x[6], C2);
    const s32x8 Ed = E - G, Gd = E + G, Add = F + Ad, Fd = F - Ad, Bdd = Bd + H, Hd = Bd - H;
    x[0] = Gd + Cd; x[7] = Gd - Cd; x[1] = Add + Bdd; x[2] = Add - Bdd; x[3] = Ed + Dd; x[4] = Ed - Dd; x[5] = Fd + Hd; x[6] = Fd - Hd;
}
static const uint8_t kZigzag[64] = {0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
template <int N> static void vp6_idct(CpuContext *c) {         // IDctSlow (64 koefisien) dan IDct10 (10 koefisien pertama)
    const uint8_t *a = g_nfsDasar + c->gpr[3], *q = g_nfsDasar + c->gpr[4]; uint8_t *ke = g_nfsDasar + c->gpr[5];
    s32x8 x[8] = {}; int32_t (*m)[8] = (int32_t (*)[8])x;
    for (int i = 0; i < N; i++) m[kZigzag[i] & 7][kZigzag[i] >> 3] = int32_t(int16_t(be16(a + 2 * i))) * int16_t(be16(q + 2 * i));   // sudah dibalik: x[kolom][baris]
    idct_1d(x);
    s32x8 y[8]; int32_t (*n)[8] = (int32_t (*)[8])y;
    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) n[j][i] = int16_t(m[i][j]);
    idct_1d(y);
    for (int i = 0; i < 8; i++) simpan16(ke + i * 16, __builtin_convertvector((y[i] + 8) >> 4, u16x8));
}
static void vp6_idct1(CpuContext *c) {                         // IDct1: hanya koefisien pertama
    const int32_t v = (int32_t(int16_t(be16(g_nfsDasar + c->gpr[3]))) * int16_t(be16(g_nfsDasar + c->gpr[4])) + 15) >> 5;
    for (int i = 0; i < 8; i++) simpan16(g_nfsDasar + c->gpr[5] + i * 16, (u16x8)uint16_t(v));
}
// Pembaca bit: +0 sisa bit, +4 kata yang sedang dibaca, +8 alamat berikutnya
struct BitFilm {
    uint32_t sisa, kata, dari; uint8_t *p;
    explicit BitFilm(uint8_t *a) : sisa(ambil(a)), kata(ambil(a + 4)), dari(ambil(a + 8)), p(a) {}
    ~BitFilm() { p32_ke(p, sisa); p32_ke(p + 4, kata); p32_ke(p + 8, dari); }
    static uint32_t ambil(const uint8_t *a) { uint32_t v; memcpy(&v, a, 4); return __builtin_bswap32(v); }
    static uint32_t topeng(uint32_t n) { return n > 31 ? ~0u : (1u << n) - 1; }
    void isi() { kata = muat_i(dari); dari += 4; }
    uint32_t satu() { if (!sisa) { isi(); sisa = 32; } return kata >> --sisa & 1; }
    uint32_t baca(uint32_t n) {
        kata &= topeng(sisa);
        if (n <= sisa) return kata >> (sisa -= n);
        const uint32_t kurang = n - sisa, atas = kata << kurang;
        isi(); sisa = 32 - kurang;
        return atas | kata >> sisa;
    }
    uint32_t token(const uint8_t *pohon, const uint8_t *tabel) {                       // VP6_ExtractTokenN
        const uint32_t v = kata & topeng(sisa), i = sisa >= 6 ? v >> (sisa - 6) : (v << 8 | g_nfsDasar[dari]) >> (sisa + 2);
        const uint32_t e = be16(tabel + 2 * i), n = e >> 12;
        if (sisa < n) { isi(); sisa += 32; }
        sisa -= n;
        if (e & 1) return e >> 1 & 31;
        uint32_t s = (e >> 1 & 31) << 25;
        do s = ambil(pohon + (s >> 25) * 12 + (satu() ? 4 : 0)); while (!(s >> 24 & 1));
        return s >> 25;
    }
    uint32_t deret() {                                                                 // jumlah blok berturut-turut
        uint32_t n = baca(2) + 1;
        if (n == 3) n += baca(2); else if (n == 4) n = satu() ? baca(6) + 11 : baca(2) + 7;
        return n;
    }
    int32_t nilai(uint32_t t, uint32_t &besar) {
        besar = muat_i(0x80558B40u + 4 * t);                                           // VP6_HuffTokenMinVal
        if (t > 9) besar += baca(11); else if (t > 4) besar += baca(t - 4);
        const uint32_t s = satu();
        return int32_t((besar ^ (0u - s)) + s);
    }
};
SISIP void simpan_h(uint8_t *p, uint32_t v) { p[0] = uint8_t(v >> 8); p[1] = uint8_t(v); }
static uint32_t vp6_token(uint8_t *k, uint8_t *koef) {         // bagian Huffman dari VP6_DecodeBlock; hasilnya batas koefisien
    BitFilm b(k + 400);
    const uint32_t bidang = BitFilm::ambil(k + 120) != 0;
    uint8_t *dc = k + 17704 + 4 * bidang, *ac = k + 17712 + 4 * bidang;
    uint32_t lalu = 0, i = 1, besar;
    if (const int32_t n = int32_t(BitFilm::ambil(dc)); n > 0) p32_ke(dc, uint32_t(n - 1));
    else {
        const uint32_t t = b.token(k + bidang * 144 + 2596, k + bidang * 128 + 12544);
        if (t == 11) return k[1535 + i];
        if (!t) p32_ke(dc, b.deret() - 1);
        else { simpan_h(koef, uint32_t(b.nilai(t, besar))); lalu = besar > 1 ? 2 : 1; }
    }
    if (const int32_t n = int32_t(BitFilm::ambil(ac)); n > 0) { p32_ke(ac, uint32_t(n - 1)); return k[1535 + i]; }
    do {
        const uint32_t pita = muat_i(0x80558B40u + 48 + 4 * i);
        const uint32_t t = b.token(k + lalu * 1728 + bidang * 864 + pita * 144 + 6772, k + lalu * 1536 + bidang * 768 + pita * 128 + 12800);
        if (t == 11) { if (i == 1) p32_ke(ac, b.deret() - 1); break; }
        if (!t) {
            const uint32_t q = i >= 6, n = b.token(k + q * 168 + 12208, k + q * 128 + 17408);
            i += (n < 8 ? n : b.baca(6) + 8) + 1; lalu = 0;
            continue;
        }
        const uint32_t v = uint32_t(b.nilai(t, besar));
        simpan_h(koef + 2 * k[1408 + i], v); i++; lalu = besar > 1 ? 2 : 1;
    } while (i < 64);
    return k[1535 + i];
}
extern "C" void func_8044404C(CpuContext *);
static void vp6_susun(CpuContext *c, uint32_t film, uint32_t blok) {                   // VP6_ReconstructBlock
    const uint32_t cara = muat_i(film + 8), letak = muat_i(film + 112), langkah = muat_i(film + 116), sisa = muat_i(film + 628), ke = muat_i(film + 580) + letak;
    if (cara && muat_i(0x805D0C80u + 4 * cara)) {              // VP6_ModeUsesMC
        c->gpr[3] = film; c->gpr[4] = muat_i(film + 648); c->gpr[5] = blok;
        func_8044404C(c);                                      // VP6_PredictFilteredBlock
        c->gpr[3] = muat_i(film + 648); c->gpr[4] = sisa; c->gpr[5] = ke; c->gpr[6] = langkah;
        return vp6_blok(c);
    }
    c->gpr[4] = ke;
    if (cara && cara != 5) { c->gpr[5] = sisa; c->gpr[6] = langkah; return vp6_intra(c); }
    c->gpr[5] = muat_i(film + (cara ? 588 : 596)) + letak; c->gpr[6] = sisa; c->gpr[7] = langkah;
    vp6_inter(c);
}
static void vp6_blok_baca(CpuContext *c) {                     // VP6_DecodeBlock(film, baris, kolom, blok)
    const uint32_t film = c->gpr[3], blok = c->gpr[6]; uint8_t *k = g_nfsDasar + film;
    const uint32_t koef = muat_i(film + 4) + blok * 128; uint8_t *K = g_nfsDasar + koef;
    uint32_t batas;
    if (muat_i(film + 17700)) batas = vp6_token(k, K);
    else batas = game(c, 0x804482D4u, film, koef, uint32_t(muat_i(film + 120) != 0), muat_i(film + 188), muat_i(film + 192)) & 255;
    const uint32_t bingkai0 = muat_i(0x80558B40u + 436 + 4 * muat_i(film + 8)), bingkai = bingkai0 & 255;
    uint8_t *atas = g_nfsDasar + muat_i(film + 188), *kiri = g_nfsDasar + muat_i(film + 192), *akhir = g_nfsDasar + muat_i(film + 196) + 2 * bingkai;
    int32_t duga = 0, n = 0;
    if (bingkai == be16(kiri + 8)) { duga = int16_t(be16(kiri + 10)); n = 1; }
    if (bingkai == be16(atas + 8)) { duga += int16_t(be16(atas + 10)); n++; }
    if (!n) duga = int16_t(be16(akhir));
    if (n == 2) { duga += duga >> 15 & 1; duga >>= 1; }
    const uint32_t dc = (be16(K) + uint32_t(duga)) & 0xFFFF, jenis = muat_i(film + 12 + 4 * blok);
    simpan_h(K, dc); simpan_h(akhir, dc);
    for (uint8_t *p : {kiri, atas}) { p32_ke(p + 4, jenis); simpan_h(p + 10, dc); simpan_h(p + 8, bingkai0); }
    // idct[] memilih IDct1, IDct10 atau IDctSlow menurut batas koefisien
    c->gpr[3] = koef; c->gpr[4] = muat_i(muat_i(film + 316) + 4 * g_nfsDasar[c->gpr[2] - 22000 + blok] + 384); c->gpr[5] = muat_i(film + 628);
    if (batas <= 1) { vp6_idct1(c); memset(K, 0, 2); }
    else if (batas <= 10) { vp6_idct<10>(c); memset(K, 0, 24); memset(K + 32, 0, 8); memset(K + 48, 0, 8); memset(K + 64, 0, 2); }
    else { vp6_idct<64>(c); memset(K, 0, 128); }
    vp6_susun(c, film, blok);
}
