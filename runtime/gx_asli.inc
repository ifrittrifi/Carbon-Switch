// Penyetel GX milik SDK yang dipanggil puluhan ribu kali per detik, ditulis langsung (byte FIFO dan bayangan __GXData sama
// persis dengan kode asli). Disertakan oleh cepat.inc, tempat pembungkusnya.
SISIP uint32_t gx_data(CpuContext *c) { return muat_i(c->gpr[2] - 21512); }
SISIP void bidang_isi(uint32_t &v, uint32_t isi, int geser, uint32_t topeng) { v = (v & ~topeng) | (isi << geser & topeng); }
SISIP void gx_nol(uint32_t gx) { g_nfsDasar[gx + 2] = g_nfsDasar[gx + 3] = 0; }
SISIP void gx_satu(uint32_t gx) { g_nfsDasar[gx + 2] = 0; g_nfsDasar[gx + 3] = 1; }
SISIP void bp_kirim(uint32_t v) { uint8_t d[5]; d[0] = 0x61; p32_ke(d + 1, v); nfs_fifo(d, 5); }
SISIP void cp_kirim(uint32_t reg, uint32_t v) { uint8_t d[6]; d[0] = 8; d[1] = uint8_t(reg); p32_ke(d + 2, v); nfs_fifo(d, 6); }
SISIP void xf_satu(uint32_t reg, uint32_t v) { uint8_t d[9]; d[0] = 0x10; p32_ke(d + 1, reg); p32_ke(d + 5, v); nfs_fifo(d, 9); }
static void gx_larik(CpuContext *c) {                      // GXSetArray(attr, dasar, langkah)
    const uint32_t i = (c->gpr[3] == 25 ? 10 : c->gpr[3]) - 9;
    cp_kirim(i | 0xA0, c->gpr[4] & 0x3FFFFFFF); cp_kirim(i | 0xB0, c->gpr[5]);
}
static void gx_vcd(uint32_t gx) {                          // __GXSetVCD
    const uint32_t a = muat_i(gx + 20), b = muat_i(gx + 24), n = g_nfsDasar[gx + 1317] ? 2 : g_nfsDasar[gx + 1316] != 0;
    const auto nolDepan = [](uint32_t v) { return v ? uint32_t(__builtin_clz(v)) : 32u; };
    cp_kirim(0x50, a); cp_kirim(0x60, b);
    xf_satu(0x1008, ((33 - nolDepan(b & 0xFFFF)) << 3 & ~15u) | (33 - nolDepan(a >> 13 & 15)) >> 1 | n << 2);
    gx_satu(gx);
}
SISIP void gx_indeks_matriks(uint32_t gx, bool kedua) {    // __GXSetMatrixIndex
    const uint32_t v = muat_i(gx + (kedua ? 132 : 128));
    cp_kirim(kedua ? 0x40 : 0x30, v); xf_satu(kedua ? 0x1019 : 0x1018, v); gx_satu(gx);
}
extern "C" { void func_804A3E34(CpuContext *); void func_804A3970(CpuContext *); void func_804A8060(CpuContext *); void func_804A7DF0(CpuContext *); }
static void gx_kotor(CpuContext *c) {                      // __GXSetDirtyState
    const uint32_t gx = gx_data(c), d = muat_i(gx + 1532);
    if (d & 1) su_semua(c);
    if (d & 4) { bp_kirim(muat_i(gx + 596)); gx_nol(gx); }
    if (d & 8) gx_vcd(gx);
    if (d & 0x10) func_804A3E34(c);                        // __GXSetVAT
    if (d & 0x18) func_804A3970(c);                        // __GXCalculateVLim
    if (d & ~0xFFu) {
        for (uint32_t i = 0; i < 4; i++) if (d >> (8 + i) & 1) xf_satu(0x100A + i, muat_i(gx + 168 + 4 * i));
        const uint32_t mode = muat_i(gx + 596);
        if (d & 0x01000000) xf_satu(0x1009, mode >> 4 & 7);
        for (uint32_t i = 0; i < 4; i++) if (d >> (12 + i) & 1) xf_satu(0x100E + i, muat_i(gx + 184 + 4 * i));
        if (d & 0x02000000) xf_satu(0x103F, mode & 15);
        for (uint32_t b = d >> 16 & 255, i = 0; b; b >>= 1, i++) if (b & 1) { xf_satu(0x1040 + i, muat_i(gx + 200 + 4 * i)); xf_satu(0x1050 + i, muat_i(gx + 232 + 4 * i)); }
        if (d & 0x04000000) { gx_indeks_matriks(gx, false); gx_indeks_matriks(gx, true); }
        if (d & 0x10000000) func_804A8060(c);              // __GXSetViewport
        if (d & 0x08000000) func_804A7DF0(c);              // __GXSetProjection
        gx_satu(gx);
    }
    simpan_i(gx + 1532, 0);
}
static void gx_urutan(CpuContext *c) {                     // GXSetTevOrder(tahap, koordinat, map, warna)
    const uint32_t gx = gx_data(c), t = c->gpr[3], map = c->gpr[5], m = map & ~0x100u, r = gx + 336 + (t >> 1) * 4, geser = t & 1 ? 12 : 0;
    uint32_t koord = c->gpr[4], v = muat_i(r), pakai = muat_i(gx + 1512);
    simpan_i(gx + 1444 + 4 * t, map);
    if (int32_t(koord) >= 8) { pakai &= ~(1u << t); koord = 0; } else pakai |= 1u << t;
    simpan_i(gx + 1512, pakai);
    const uint32_t warna = c->gpr[6] == 255 ? 7 : muat_i(0x805DCBB8u + 4 * c->gpr[6]);   // c2r
    bidang_isi(v, m >= 8 ? 0 : m, geser, 7u << geser);
    bidang_isi(v, koord, geser + 3, 7u << (geser + 3));
    bidang_isi(v, warna, geser + 7, 7u << (geser + 7));
    bidang_isi(v, map != 255 && !(map & 0x100), geser + 6, 1u << (geser + 6));
    simpan_i(r, v); bp_kirim(v); gx_nol(gx);
    simpan_i(gx + 1532, muat_i(gx + 1532) | 1);
}
template <int LETAK> static void gx_operasi(CpuContext *c) {   // GXSetTevColorOp, GXSetTevAlphaOp(tahap, op, bias, skala, batas, keluar)
    const uint32_t gx = gx_data(c), a = gx + LETAK + 4 * c->gpr[3], op = c->gpr[4];
    uint32_t v = muat_i(a);
    bidang_isi(v, op, 18, 0x40000);
    if (int32_t(op) <= 1) { bidang_isi(v, c->gpr[6], 20, 0x300000); bidang_isi(v, c->gpr[5], 16, 0x30000); }
    else { bidang_isi(v, op, 19, 0x300000); v |= 0x30000; }
    bidang_isi(v, c->gpr[7], 19, 0x80000); bidang_isi(v, c->gpr[8], 22, 0xC00000);
    bp_kirim(v); simpan_i(a, v); gx_nol(gx);
}
static void gx_susunan(CpuContext *c) {                    // GXSetVtxDesc(attr, jenis)
    const uint32_t gx = gx_data(c), t = c->gpr[3], j = c->gpr[4];
    uint32_t a = muat_i(gx + 20); uint8_t *n = g_nfsDasar + gx + 1316;
    if (t < 9) bidang_isi(a, j, int(t), 1u << t);
    else if (t == 9) bidang_isi(a, j, 9, 0x600);
    else if (t == 11) bidang_isi(a, j, 13, 0x6000);
    else if (t == 12) bidang_isi(a, j, 15, 0x18000);
    else if (t >= 13 && t <= 20) { const int g = int(t - 13) * 2; uint32_t b = muat_i(gx + 24); bidang_isi(b, j, g, 3u << g); simpan_i(gx + 24, b); }
    else if (t == 10 || t == 25) { const int k = t == 25; if (j) { n[k] = 1; n[!k] = 0; simpan_i(gx + 1312, j); } else n[k] = 0; }
    if (n[0] || n[1]) bidang_isi(a, muat_i(gx + 1312), 11, 0x1800); else a &= ~0x1800u;
    simpan_i(gx + 20, a); simpan_i(gx + 1532, muat_i(gx + 1532) | 8);
}
static void gx_koordinat(CpuContext *c) {                  // GXSetTexCoordGen2(tujuan, fungsi, sumber, matriks, normal, matriks akhir)
    static const uint8_t baris[21] = {0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 5, 5, 5, 5, 5, 5, 5, 2, 2};
    const uint32_t gx = gx_data(c), ke = c->gpr[3], f = c->gpr[4], s = c->gpr[5];
    const uint32_t bentuk = s < 4 ? 4 : 0, b = (s < 21 ? baris[s] : 5) << 7;
    uint32_t v = 0;
    if (f == 1) v = bentuk | b;
    else if (f == 0) v = bentuk | b | 2;
    else if (f == 10) v = bentuk | (s == 19 ? 0x20 : 0x30) | 0x100;
    else if (f < 10) v = bentuk | 0x10 | b | ((s - 12) << 12 & 0x7000) | ((f - 2) << 15 & 0x38000);
    simpan_i(gx + 200 + 4 * ke, v);
    simpan_i(gx + 232 + 4 * ke, ((c->gpr[8] - 64) & 63) | (c->gpr[7] << 8 & 0x100));
    const uint32_t k = ke > 6 ? 7 : ke, a = gx + (k < 4 ? 128 : 132); const int g = k < 4 ? 6 + 6 * int(k) : 6 * int(k - 4);
    uint32_t i = muat_i(a); bidang_isi(i, c->gpr[6], g, 63u << g); simpan_i(a, i);
    simpan_i(gx + 1532, muat_i(gx + 1532) | 0x10000u << ke | 0x04000000);
}
static uint32_t gx_daerah(CpuContext *c, uint32_t obj, uint32_t map) {   // __GXDefaultTexRegionCallback
    const int32_t fmt = int32_t(muat_i(obj + 20)); const bool mip = g_nfsDasar[obj + 31] & 1;
    return gx_data(c) + (map & 7) * 16 + (fmt == 6 ? (mip ? 856 : 728) : fmt >= 8 && fmt < 11 ? 600 : mip ? 728 : 600);
}
static void gx_kanal(CpuContext *c) {                      // GXSetChanCtrl(kanal, nyala, sumber sekitar, sumber bahan, lampu, sebar, redup)
    const uint32_t gx = gx_data(c), k = c->gpr[3], i = k & 3, lampu = c->gpr[7], redup = c->gpr[9];
    const uint32_t v = (c->gpr[4] & 1) << 1 | (c->gpr[6] & 1) | (c->gpr[5] & 1) << 6 | (redup ? c->gpr[8] & 3 : 0) << 7 | uint32_t(redup != 2) << 9 | uint32_t(redup != 0) << 10
        | (lampu << 2 & 0x3C) | (lampu << 7 & 0x7800);
    uint32_t kotor = 0x1000u << i;
    simpan_i(gx + 184 + 4 * i, v);
    if (k == 4) { simpan_i(gx + 192, v); kotor |= 0x5000; } else if (k == 5) { simpan_i(gx + 196, v); kotor |= 0xA000; }
    simpan_i(gx + 1532, muat_i(gx + 1532) | kotor);
}
