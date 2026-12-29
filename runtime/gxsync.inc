// Sinkronisasi frame. Tiap akhir frame game memanggil GXSetDrawDone (eSendDrawDone); GPU Wii menyela saat sampai di titik
// itu, dan callback-nya (cb_DrawDone) mengisi penanda yang ditunggu eWaitDrawDone sebelum memakai ulang vertex dan matriks.
// Di sini "GPU sampai" berarti pengurai sudah selesai membaca semua data sebelum titik itu. Disertakan dari guest.cpp.
namespace {
struct Token { uint32_t nomor, nilai; };
std::deque<Token> g_token;
uint32_t g_tokenTampil, g_selesaiNomor;
bool g_selesaiBelum;
}
static void gx_token_tulis(uint32_t nilai) {
    if (g_token.size() > 256) g_token.pop_front();
    g_token.push_back({gx_nomor_kini(), nilai});
}
static uint32_t gx_token_baca() {   // GXReadDrawSync: token terakhir yang sudah dilewati GPU
    while (!g_token.empty() && gx_nomor_selesai(g_token.front().nomor)) {
        g_tokenTampil = g_token.front().nilai;
        g_token.pop_front();
    }
    return g_tokenTampil;
}
static void gx_selesai_pasang() {
    g_selesaiNomor = gx_nomor_baru();
    g_selesaiBelum = true;
}
static bool gx_selesai_belum() { return g_selesaiBelum; }
static void gx_selesai_antar(CpuContext *c) {   // isi GXFinishInterruptHandler
    if (!g_selesaiBelum || !gx_nomor_selesai(g_selesaiNomor)) return;
    g_selesaiBelum = false;
    MemoryInline::Write8Slow(kDrawDone, 1);
    ios_reply(c, MemoryInline::Read32Slow(kDrawDoneCB), 0, 0);
    ios_reply(c, kOSWakeupThread, kFinishQueue, 0);
}
static void sela(CpuContext *c);   // vi.inc
// GPU bisa menahan lama (layar 60 Hz). Di Wii interupsi layar dan suara tetap menyela putaran tunggu ini; tanpa itu film, yang
// putarannya tidak pernah tidur, kehabisan kesempatan dilayani: detak layar jatuh ke 7 per detik dan suara putus-putus.
static void gx_selesai_tunggu(CpuContext *c) {
    const uint64_t nomor = gx_kirim();
    while (!gx_tunggu(nomor, 1000)) sela(c);
    gx_selesai_antar(c);
}
