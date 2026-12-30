// Kontrol: gamepad Switch ditampilkan ke game sebagai Wii Remote + Nunchuk di kanal 1 (game ini tidak mengenal Classic
// Controller: device_infos hanya berisi jenis 0 dan 1). Disertakan dari guest.cpp. Yang diganti hanya WPADProbe dan
// KPADRead; pemetaan ke aksi mobil tetap kode game.
// KPADStatus SDK 2006 (136 byte): tombol 0..8, akselerometer 12, pointer 32, jenis perangkat 92, Nunchuk 96 (stik) dan
// 104 (akselerometer), galat 133.
static uint32_t float_bits(float f) { uint32_t u; __builtin_memcpy(&u, &f, 4); return u; }

static void wpad_probe(CpuContext *c) {
    const bool first = c->gpr[3] == 0;
    if (c->gpr[4]) MemoryInline::Write32Slow(c->gpr[4], first ? 1 : 253);   // 1 = Nunchuk, 253 = tidak ada
    c->gpr[3] = first ? 0 : (uint32_t)-1;                                   // -1 = WPAD_ERR_NO_CONTROLLER
}
static void kpad_read(CpuContext *c) {
    const uint32_t chan = c->gpr[3], at = c->gpr[4];
    if (chan != 0 || !at || (int32_t)c->gpr[5] < 1) { c->gpr[3] = 0; return; }
    HostPad p;
    host_pad_get(&p);
    static uint32_t prev;
    static int calls;
    const uint32_t kini = p.buttons & 0x0400 ? 0x0010 : 0,   // hanya + (mis. menutup pesan pustaka); selebihnya lewat pad_nilai
                   trig = kini & ~prev, release = prev & ~kini;
    prev = kini;
    if (!calls++) host_log("[pad] game membaca kontroler (Wii Remote + Nunchuk)");
    auto w = [at](uint32_t o, uint32_t v) { MemoryInline::Write32Slow(at + o, v); };
    for (uint32_t i = 0; i < 136; i += 4) w(i, 0);
    w(0, kini); w(4, trig); w(8, release);
    w(16, float_bits(-1.0f));             // gravitasi: remote diam mendatar
    w(24, float_bits(1.0f));              // besar percepatan
    w(52, float_bits(1.0f));              // cakrawala (1, 0)
    w(92, 1);                             // Nunchuk terpasang
    w(96, float_bits(p.lx)); w(100, float_bits(p.ly));
    w(108, float_bits(-1.0f));
    w(116, float_bits(1.0f));
    c->gpr[3] = 1;
}

// ---- pemetaan tombol per aksi ----
// Game membaca nilai 55 masukan (device_infos, 80557A70) lalu memetakannya ke aksi lewat ATTRIBUTES.BIN. Di sini tiap aksi
// diberi masukan sendiri: nama masukan pada catatan pemetaan diganti (peta_catatan), dan nilainya diisi dari gamepad sesudah
// GameDevice::FetchValues (pad_nilai). Aksi yang tidak ada di tabel dilepas. Berlaku untuk semua susunan kontroler.
enum : uint32_t { P_ATAS = 1, P_KIRI = 2, P_ZR = 4, P_X = 8, P_A = 0x10, P_Y = 0x20, P_B = 0x40, P_ZL = 0x80, P_R = 0x200, P_PLUS = 0x400,
                  P_MIN = 0x1000, P_L = 0x2000, P_BAWAH = 0x4000, P_KANAN = 0x8000, P_R3 = 0x10000 };
enum : uint8_t { S_TIDAK, S_LX_NEG, S_LX_POS, S_RX_NEG, S_RX_POS, S_RY_POS, S_RY_NEG, S_RY_BAWAH, S_PETA_ATAS, S_PETA_BAWAH, S_PETA_KIRI, S_PETA_KANAN };   // S_RY_BAWAH: ditekan bila lewat setengah; S_PETA_*: D-pad, dan stik kiri selama peta kota terbuka
struct Aksi { const char *nama; uint32_t tombol; uint8_t stik; };
static const Aksi kAksi[] = {
    // balapan dan jelajah bebas
    {"GAMEACTION_STEERLEFT", 0, S_LX_NEG}, {"GAMEACTION_STEERRIGHT", 0, S_LX_POS},
    {"GAMEACTION_GAS", P_B}, {"GAMEACTION_BRAKE", P_Y}, {"GAMEACTION_HANDBRAKE", P_R}, {"GAMEACTION_NOS", P_L},
    {"GAMEACTION_GAMEBREAKER", P_A}, {"GAMEACTION_CREWDEFENSIVE", P_X}, {"CAMERAACTION_LOOKBACK", 0, S_RY_BAWAH}, {"CAMERAACTION_CHANGE", P_R3},
    {"GAMEACTION_SHIFTUP", P_ZR}, {"GAMEACTION_SHIFTDOWN", P_ZL}, {"GAMEACTION_RESET", P_MIN},
    {"HUDACTION_PAUSEREQUEST", P_PLUS}, {"HUDACTION_ENGAGE_EVENT", P_ATAS}, {"HUDACTION_PAD_LEFT", P_KIRI}, {"HUDACTION_PAD_RIGHT", P_KANAN},
    {"HUDACTION_SKIPNIS", P_PLUS | P_B},
    // menu
    {"FRONTENDACTION_UP", P_ATAS, S_PETA_ATAS}, {"FRONTENDACTION_DOWN", P_BAWAH, S_PETA_BAWAH}, {"FRONTENDACTION_LEFT", P_KIRI, S_PETA_KIRI}, {"FRONTENDACTION_RIGHT", P_KANAN, S_PETA_KANAN},
    {"FRONTENDACTION_ACCEPT", P_B}, {"FRONTENDACTION_CANCEL", P_X}, {"FRONTENDACTION_START", P_PLUS},
    {"FRONTENDACTION_BUTTON1", P_ZR},                                             // Showcase (mode foto)
    {"FRONTENDACTION_BUTTON4", P_Y},                                              // jual mobil, tambah lapisan vinil
    {"FRONTENDACTION_BUTTON5", P_A},                                              // O di PS2: ulangi balapan, hapus SMS atau lapisan vinil, dll.
    {"FRONTENDACTION_LTRIGGER", P_L}, {"FRONTENDACTION_RTRIGGER", P_R},           // kurangi heat, tambah impound strike
    {"FRONTENDACTION_RUP", 0, S_RY_POS}, {"FRONTENDACTION_RDOWN", 0, S_RY_NEG}, {"FRONTENDACTION_RLEFT", 0, S_RX_NEG}, {"FRONTENDACTION_RRIGHT", 0, S_RX_POS},
};
static constexpr uint32_t kJumlahAksi = sizeof kAksi / sizeof *kAksi, kMasukan = 55;
static_assert(kJumlahAksi < kMasukan);     // masukan terakhir selalu 0: tempat aksi yang dilepas

static bool g_petaBuka, g_petaHud;         // sedang di dalam InputMapping::InputMapping; koleksi ini berisi aksi HUD
static uint32_t g_petaDev, g_petaArea, g_petaNama;    // catatan sementara di tumpukan game; nomor masukan untuk aksi yang sedang dibaca
static bool g_petaGas, g_petaTambah;       // koleksi mengemudi; aksi yang tidak punya catatan di koleksi ini, dibuatkan
static uint32_t g_petaTerlihat = ~0u;      // retrace terakhir peta kota membaca masukannya

static void peta_aksi(uint32_t nama) {     // getActionIDString
    if (!g_petaBuka) return;
    const std::string n = nama ? guest_str(nama) : std::string();
    g_petaNama = kMasukan - 1;
    for (uint32_t i = 0; i < kJumlahAksi; i++) if (n == kAksi[i].nama) g_petaNama = i;
    g_petaTambah = false;
}
static uint32_t peta_jumlah(uint32_t n) {   // Attribute::GetLength: jumlah catatan untuk aksi yang sedang dibaca
    if (!g_petaBuka || g_petaNama >= kJumlahAksi) return n;
    const std::string a = kAksi[g_petaNama].nama;
    if (n && a == "HUDACTION_ENGAGE_EVENT") g_petaHud = true;
    if (n && a == "GAMEACTION_GAS") g_petaGas = true;
    // peta kota dan SMS tidak dipasang di versi Wii; sebagian susunan kontroler juga tidak memuat semua aksi mengemudi
    if (!n) g_petaTambah = (g_petaHud && a.rfind("HUDACTION_PAD_", 0) == 0) || (g_petaGas && (a.rfind("GAMEACTION_", 0) == 0 || a.rfind("CAMERAACTION_", 0) == 0));
    return g_petaTambah ? 1 : n;
}
static uint32_t peta_catatan(uint32_t asli) {   // ControllerDataRecord: +0 hash dan +4 nama masukan, +8 jenis, +12 dan +16 daerah mati
    if (!g_petaBuka) return asli;
    for (uint32_t i = 0; i < 32; i += 4) MemoryInline::Write32Slow(g_petaArea + i, g_petaTambah ? 0 : MemoryInline::Read32Slow(asli + i));
    if (g_petaTambah) MemoryInline::Write32Slow(g_petaArea + 8, 1);   // jenis yang sama dengan catatan tombol lain
    MemoryInline::Write32Slow(g_petaArea, MemoryInline::Read32Slow(MemoryInline::Read32Slow(g_petaDev + 20) + g_petaNama * 16 + 4));   // hash di DeviceScalar
    MemoryInline::Write32Slow(g_petaArea + 4, MemoryInline::Read32Slow(0x80557A70 + g_petaNama * 16 + 8));
#ifndef __SWITCH__
    if (getenv("SIM_PETA")) host_log("[peta] %s -> %s jenis=%u", g_petaNama < kJumlahAksi ? kAksi[g_petaNama].nama : "(dilepas)", guest_str(MemoryInline::Read32Slow(g_petaArea + 4)).c_str(), MemoryInline::Read32Slow(g_petaArea + 8));
#endif
    return g_petaArea;
}
// Bagian tengah mati seperti clamp_stick (KPAD) untuk Nunchuk: 15 dari sekitar 96. Titik penuh diambil dari kurva kemiringan
// remote milik game (dead zone luar 0,2 / 0,3 / 0,4 untuk Low / Medium / High), karena kurva stiknya sama untuk ketiganya.
static float setir_stik(const HostPad &p) {
    constexpr float kMati = 15 / 96.0f;
    static constexpr float kPenuh[3] = {0.8f, 0.7f, 0.6f};
    const float r = std::sqrt(p.lx * p.lx + p.ly * p.ly), penuh = kPenuh[config().peka_setir];
    if (r <= kMati) return 0;
    return p.lx / r * (r >= penuh ? 1.0f : (r - kMati) / (penuh - kMati));
}
static void pad_nilai(uint32_t dev) {
    const uint32_t nilai = MemoryInline::Read32Slow(dev + 28);
    if (!nilai || MemoryInline::Read32Slow(dev + 32) != 0) return;
    HostPad p;
    host_pad_get(&p);
    static uint32_t prev;
    static int logged;
    if (const uint32_t trig = p.buttons & ~prev; trig && logged < 40) { logged++; host_log("[pad] tombol 0x%04X", trig); }
    prev = p.buttons;
    auto pos = [](float v) { return v > 0 ? v > 1 ? 1.0f : v : 0.0f; };
    for (uint32_t i = 0; i < kMasukan; i++) {
        float v = 0;
        if (i < kJumlahAksi) {
            if (p.buttons & kAksi[i].tombol) v = 1;
            const bool peta = g_retrace - g_petaTerlihat < 12;
            switch (kAksi[i].stik) {
            case S_PETA_ATAS: if (peta) v = std::max(v, pos((p.ly - 0.2f) / 0.8f)); break;
            case S_PETA_BAWAH: if (peta) v = std::max(v, pos((-p.ly - 0.2f) / 0.8f)); break;
            case S_PETA_KIRI: if (peta) v = std::max(v, pos((-p.lx - 0.2f) / 0.8f)); break;
            case S_PETA_KANAN: if (peta) v = std::max(v, pos((p.lx - 0.2f) / 0.8f)); break;
            case S_LX_NEG: v = pos(-setir_stik(p)); break;
            case S_LX_POS: v = pos(setir_stik(p)); break;
            case S_RX_NEG: v = pos(-p.rx); break;
            case S_RX_POS: v = pos(p.rx); break;
            case S_RY_POS: v = pos(p.ry); break;
            case S_RY_NEG: v = pos(-p.ry); break;
            case S_RY_BAWAH: v = p.ry < -0.5f ? 1 : 0; break;
            }
        }
        MemoryInline::Write32Slow(nilai + i * 4, float_bits(v));
    }
}
