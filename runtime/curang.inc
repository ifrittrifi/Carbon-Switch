// Cheat dari config.ini bagian [cheat]. Semua mati secara bawaan; nilai dan alamat diambil dari fungsi game sendiri.
static uint32_t g32(uint32_t a) { return MemoryInline::Read32Slow(a); }
static void p32(uint32_t a, uint32_t v) { MemoryInline::Write32Slow(a, v); }
static float gf(uint32_t a) { const uint32_t v = g32(a); float f; memcpy(&f, &v, 4); return f; }
static void pf(uint32_t a, float f) { uint32_t v; memcpy(&v, &f, 4); p32(a, v); }
// panggil fungsi game dari dalam hook; register pemanggil tidak berubah
static uint32_t game(CpuContext *c, uint32_t f, uint32_t a = 0, uint32_t b = 0, uint32_t d = 0, uint32_t e = 0, uint32_t g = 0) {
    const TranslatedFunctionInfo *t = TranslatedFunctionRegistry::FindByAddressPtr(f);
    if (!t) { host_log("[cheat] fungsi 0x%08X tidak ada", f); return 0; }
    const CpuContext simpan = *c;
    c->gpr[1] -= 0x100; p32(c->gpr[1], simpan.gpr[1]);
    c->gpr[3] = a; c->gpr[4] = b; c->gpr[5] = d; c->gpr[6] = e; c->gpr[7] = g;
    t->rawCpuInvoker(c);
    const uint32_t r = c->gpr[3];
    *c = simpan;
    return r;
}
static uint32_t maya(CpuContext *c, uint32_t obj, uint32_t slot) { return obj ? game(c, g32(g32(obj) + slot), obj) : 0; }   // fungsi virtual
// tambahan untuk selang dt detik: persen dari penuh tiap 0,1 detik (semua ukuran ini 0..1 di dalam game)
static float isi_ulang(float kini, int persen, float dt) { return std::min(1.0f, kini + persen / 100.0f * dt * 10.0f); }

// ---------------- nitro, speedbreaker, kru ----------------
ASLI(802FE288)
extern "C" void __wrap_func_802FE288(CpuContext *c) {      // EngineRacer::DoNos(this, tunings, dt, tombol)
    const uint32_t mesin = c->gpr[3]; const float dt = c->fpr[1].d;
    __real_func_802FE288(c);
    if (const int p = config().regen_nitro; p && maya(c, g32(mesin + 44), 40)) pf(mesin + 240, isi_ulang(gf(mesin + 240), p, dt));   // hanya mobil pemain
}
ASLI(80338D5C)
extern "C" void __wrap_func_80338D5C(CpuContext *c) {      // LocalPlayer::DoGameBreaker(this, dt, dt nyata)
    const uint32_t ini = c->gpr[3]; const float dt = c->fpr[2].d;
    __real_func_80338D5C(c);
    if (const int p = config().regen_speedbreaker) pf(ini + 120, isi_ulang(gf(ini + 120), p, dt));
}
ASLI(80045358)
extern "C" void __wrap_func_80045358(CpuContext *c) {      // AIWingman::UpdatePowerup(this, dt); tenaga di AIPowerup (+80)
    const uint32_t ini = c->gpr[3]; const float dt = c->fpr[1].d; const int p = config().regen_kru;
    if (p && gf(ini + 24) > 0) pf(ini + 24, -1.0f);        // masa tunggu di awal balapan, yang menimpa isinya tiap frame
    __real_func_80045358(c);
    if (p && g32(ini + 108) != 3) pf(ini + 100, isi_ulang(gf(ini + 100), p, dt));   // 3 = habis, sedang ditutup oleh game
}

// ---------------- poin drift ----------------
ASLI(802A3FAC)
SKIP(802A3FAC, "DriftScoring::ComputeAwardedMultiplier", (__real_func_802A3FAC(c), c->fpr[1].d *= config().kali_drift))

// ---------------- lawan bodoh ----------------
// AIActionRace dan aksi Canyon dipakai lawan; kru pemain memakai AIActionRaceWingman dan polisi aksi lain, jadi tidak ikut
static bool lawan_bodoh(CpuContext *c, uint32_t aksi) { return config().ai_bodoh && !maya(c, g32(aksi + 36), 44); }
static void pelankan(CpuContext *c, void (*asli)(CpuContext *)) {
    const uint32_t ini = c->gpr[3], laju = c->gpr[4], tarik = c->gpr[5];
    asli(c);
    if (lawan_bodoh(c, ini)) { pf(laju, gf(laju) * 0.35f); pf(tarik, gf(tarik) * 0.5f); }
}
ASLI(8002760C) ASLI(800296B0) ASLI(80029D18) ASLI(80027680) ASLI(800298DC)
extern "C" void __wrap_func_8002760C(CpuContext *c) { pelankan(c, __real_func_8002760C); }   // AIActionRace::GetDesiredSpeedAndAccel
extern "C" void __wrap_func_800296B0(CpuContext *c) { pelankan(c, __real_func_800296B0); }   // AIActionTougeRace
extern "C" void __wrap_func_80029D18(CpuContext *c) { pelankan(c, __real_func_80029D18); }   // AIActionTougePursuit
extern "C" void __wrap_func_80027680(CpuContext *c) { if (lawan_bodoh(c, c->gpr[3])) c->gpr[3] = 0; else __real_func_80027680(c); }   // WantNOS
extern "C" void __wrap_func_800298DC(CpuContext *c) { if (lawan_bodoh(c, c->gpr[3])) c->gpr[3] = 0; else __real_func_800298DC(c); }

// ---------------- semua mobil di toko ----------------
// Mobil lalu lintas dan polisi punya model tetapi tidak punya data mobil yang bisa dikemudikan pemain. Game sendiri sudah
// membuat beberapa (player_firetruck, player_dumptruck, player_cop): mesin mobil balap, model lalu lintas. Di sini cara
// yang sama dipakai untuk sisanya, dengan sasis dan suara/efek dari mobil lalu lintasnya. Datanya selalu didaftarkan, supaya save
// yang memuat mobil itu tetap bisa dibuka walau cheat dimatikan.
constexpr uint32_t kPvehicle = 0x4A97EC8F, kKunciMobil = 0x4E580000, kFeBonus = 0xF93A05C4;
// Gandengan (hanya bagian belakang, tanpa mobilnya) dan helikopter tidak dijual, tetapi tetap terdaftar di urutan yang sama: nomor urut dipakai
// sebagai kunci di save, dan yang terlanjur dibeli tetap bisa dibuka.
struct MobilTambahan { const char *model, *nama; bool tidakDijual = false; };
static const MobilTambahan kMobilTambahan[] = {
    {"SEMI", "SEMI TRUCK"}, {"TRAILERA", "TRAILER A", true}, {"TRAILERB", "TRAILER B", true},
    {"TRAFHA", "HATCHBACK"}, {"TRAFSUVA", "SUV"}, {"TRAF4DSEDB", "SEDAN B"}, {"TRAFFICCOUP", "COUPE"}, {"TRAF4DSEDA", "SEDAN A"},
    {"TRAF4DSEDC", "SEDAN C"}, {"TRAFCAMPER", "CAMPER", true}, {"TRAFCEMTR", "CEMENT TRUCK"}, {"TRAFGARB", "GARBAGE TRUCK"}, {"TRAFMINIVAN", "MINIVAN"},
    {"TRAFNEWS", "NEWS VAN"}, {"TRAFPICKUPA", "PICKUP"}, {"TRAFSTWAG", "STATION WAGON"}, {"TRAFVANB", "VAN"}, {"TRAFTAXI", "TAXI"},
    {"TRAFCOURT", "COURTESY CAR"}, {"TRAFAMB", "AMBULANCE"}, {"TRAILERLOG", "LOG TRAILER", true}, {"TRAILERCON", "CONTAINER", true},
    {"TRAILERCRATE", "CRATE TRAILER", true}, {"TRAILERCMT", "TANK TRAILER", true}, {"TRAILERBOX", "BOX TRAILER", true}, {"COPHELI", "HELICOPTER", true},
    {"COPSPORT", "INTERCEPTOR"}, {"COPGHOST", "UNMARKED CAR"},
    {"COPSUVL", "POLICE SUV 2"}, {"COPGTO", "POLICE GTO"}, {"COPGTOGHOST", "UNMARKED GTO"}, {"COPSPORTGHOST", "UNMARKED Z06"},
};
constexpr uint32_t kJumlahTambahan = sizeof kMobilTambahan / sizeof *kMobilTambahan;
#ifndef __SWITCH__
int g_simToko = -1;
#endif
static bool g_tokoSusun, g_tokoBuka;
static std::vector<uint32_t> g_tokoPilih;          // nomor mobil yang tampil di toko

static uint32_t koleksi(CpuContext *c, uint32_t kunci) { return game(c, 0x8007DD44, kPvehicle, kunci); }   // Attrib::FindCollection
static uint32_t teks_baru(CpuContext *c, const char *s) {
    const uint32_t a = game(c, 0x8029ED78, strlen(s) + 1);
    for (uint32_t i = 0; i <= strlen(s); i++) MemoryInline::Write8Slow(a + i, s[i]);
    return a;
}
static void mobil_daftar(CpuContext *c) {
    if (koleksi(c, kKunciMobil)) return;
    const uint32_t kelas = game(c, 0x80078F84, g32(0x806F8C44), kPvehicle);     // Database::GetClass
    if (!kelas) return;
    std::map<std::string, uint32_t> model, nama;
    for (uint32_t k = game(c, 0x80073150, kelas); k; k = game(c, 0x8007320C, kelas, k)) {   // GetFirst/NextCollection
        const uint32_t kol = koleksi(c, k), data = kol ? g32(kol + 24) : 0;
        if (!data) continue;
        nama.emplace(guest_str(g32(data + 36)), kol);
        model.emplace(guest_str(g32(data + 32)), kol);
    }
    uint32_t jadi = 0;
    for (uint32_t i = 0; i < kJumlahTambahan; i++) {
        const std::string m = kMobilTambahan[i].model;
        const auto a = model.find(m);
        const uint32_t asal = a == model.end() ? 0 : a->second;
        const bool berat = asal && gf(g32(asal + 24) + 64) >= 5000 && m != "COPHELI";
        const auto induk = nama.find(berat ? "player_dumptruck" : "player_cop");
        if (induk == nama.end()) continue;
        const uint32_t baru = game(c, 0x8029ED78, 32);
        game(c, 0x800750C8, baru, kelas, induk->second, kKunciMobil + i, 4);    // Collection(kelas, induk, kunci, cadangan)
        const uint32_t data = g32(baru + 24);
        if (asal) {
            for (uint32_t w : {28, 32, 36}) p32(data + w, g32(g32(asal + 24) + w));   // MODEL (kunci, teks) dan nama
            for (uint32_t s : {0x9C256C4Cu, 0xAFA210F0u}) {                     // suara/efek mesin dan sasis
                const uint32_t dari = game(c, 0x80076920, asal, s, 0);          // Collection::GetData
                if (!dari || !g32(dari) || !game(c, 0x80077490, baru, s, 1)) continue;   // AddAttribute
                const uint32_t ke = game(c, 0x80076920, baru, s, 0);
                p32(ke, g32(dari)); p32(ke + 4, g32(dari + 4)); p32(ke + 8, 0);
            }
        } else { const uint32_t t = teks_baru(c, m.c_str()); p32(data + 28, game(c, 0x8007AFC4, t)); p32(data + 32, t); }
        jadi++;
    }
    host_log("[cheat] %u mobil tambahan terdaftar", jadi);
}
static uint32_t profil_pemain(CpuContext *c) { const uint32_t m = g32(0x806F9750); return m ? game(c, 0x8019E29C, m, 0) : 0; }
ASLI(800B0ADC)
SKIP(800B0ADC, "FEPlayerCarDB::Default", ([](CpuContext *x) {
    // Susunan bawaan dipakai game sebagai sidik versi save: mobil tambahan tidak boleh ikut (nama kosong = dilewati)
    mobil_daftar(x);
    static uint32_t kosong; if (!kosong) kosong = teks_baru(x, "");
    uint32_t lama[kJumlahTambahan] = {}, data[kJumlahTambahan] = {};
    for (uint32_t i = 0; i < kJumlahTambahan; i++)
        if (const uint32_t k = koleksi(x, kKunciMobil + i)) { data[i] = g32(k + 24); lama[i] = g32(data[i] + 32); p32(data[i] + 32, kosong); }
    __real_func_800B0ADC(x);
    for (uint32_t i = 0; i < kJumlahTambahan; i++) if (data[i]) p32(data[i] + 32, lama[i]);
}(c)))
static void toko_bersih(CpuContext *c) {           // catatan sementara: mobil tambahan yang bukan milik pemain
    const uint32_t p = profil_pemain(c);
    if (p) for (uint32_t r = p + 564, i = 0; i < 200; i++, r += 20)
        if (g32(r) != 0xFFFFFFFFu && g32(r + 8) - kKunciMobil < kJumlahTambahan && !(g32(r + 12) & 2) && MemoryInline::Read8Slow(r + 16) == 255) p32(r, 0xFFFFFFFFu);
}
// Mobil tokoh cerita: model sama dengan mobil biasa, tetapi livery dan upgrade-nya punya susunan sendiri (PresetCar) di game.
struct MobilTokoh { const char *susunan, *nama; };         // nama kecil susunan = nama pvehicle
static const MobilTokoh kMobilTokoh[] = {
    {"CROSS", "CROSS"}, {"DARIUS", "DARIUS"}, {"ANGIE", "ANGIE"}, {"ANGIE_CASINO", "ANGIE CASINO"}, {"KENJI", "KENJI"},
    {"KENJI_CASINO", "KENJI CASINO"}, {"WOLF", "WOLF"}, {"WOLF_CASINO", "WOLF CASINO"}, {"NIKKI", "NIKKI"}, {"COLIN", "COLIN"},
    {"SAMSON", "SAMSON"}, {"YUMI", "YUMI"}, {"T1_MUSCLE_NEVILLE", "NEVILLE MUSCLE"}, {"T1_EXOTIC_NEVILLE", "NEVILLE EXOTIC"},
    {"T1_TUNER_NEVILLE", "NEVILLE TUNER"}, {"BMWM3GTRE46_CROSSCHASE", "M3 GTR CHASE"}, {"M3GTRCAREERSTART", "M3 GTR INTRO"},
};
constexpr uint32_t kJumlahTokoh = sizeof kMobilTokoh / sizeof *kMobilTokoh;
static std::map<uint32_t, uint32_t> g_tokoTokoh;   // nomor mobil di toko -> urutan kMobilTokoh
static uint32_t tokoh_teks(CpuContext *c, uint32_t i, bool nama) {
    static uint32_t teks[kJumlahTokoh][2];
    if (!teks[i][nama]) teks[i][nama] = teks_baru(c, nama ? kMobilTokoh[i].nama : kMobilTokoh[i].susunan);
    return teks[i][nama];
}
static uint32_t tokoh_sidik(CpuContext *c, uint32_t i) { return game(c, 0x801F3F8C, tokoh_teks(c, i, false)); }     // FEHashUpper
static int tokoh_cari(uint32_t nomor) { const auto a = g_tokoTokoh.find(nomor); return a == g_tokoTokoh.end() ? -1 : int(a->second); }
// Tampilan di toko: susun mobil seperti biasa, lalu pasang livery tokohnya
ASLI(800B1294)
SKIP(800B1294, "FEPlayerCarDB::BuildRideForPlayer", ([](CpuContext *x) {
    const uint32_t nomor = x->gpr[4], tumpangan = x->gpr[6];
    __real_func_800B1294(x);
    const int i = g_tokoBuka ? tokoh_cari(nomor) : -1;
    if (i >= 0) game(x, 0x803AB9A8, tumpangan, tokoh_sidik(x, i));             // RideInfo::FillWithPreset
}(c)))
// Pembelian: pakai jalan game sendiri untuk memberi mobil lawan (livery + upgrade)
ASLI(800B02A4)
extern "C" void __wrap_func_800B02A4(CpuContext *c) {      // FEPlayerCarDB::CreateNewCareerCar(this, nomor)
    static bool dalam;
    const uint32_t db = c->gpr[3];
    const int i = g_tokoBuka && !dalam ? tokoh_cari(c->gpr[4]) : -1;
    if (i < 0 || int32_t(game(c, 0x800AFCFC, db)) >= 10) return __real_func_800B02A4(c);    // GetNumCareerCars
    dalam = true;
    const uint32_t r = game(c, 0x800B0064, db, tokoh_sidik(c, i));             // AwardRivalCar
    dalam = false;
    host_log("[cheat] mobil tokoh %s dibeli: %08X", kMobilTokoh[i].susunan, r);
    c->gpr[3] = r;
}
static void toko_susun(CpuContext *c) {
    toko_bersih(c); g_tokoPilih.clear(); g_tokoTokoh.clear();
    const uint32_t db = profil_pemain(c) + 564;
    std::set<std::string> ada;
    for (int putaran = 0; putaran < 3; putaran++)  // dijual biasa, lalu mobil bonus, lalu mobil khusus: satu untuk tiap model
        for (uint32_t r = db, i = 0; i < 200; i++, r += 20) {
            const uint32_t bendera = g32(r + 12);
            if (g32(r) == 0xFFFFFFFFu || !(bendera & (putaran ? 0x20 : 1)) || g32(r) == 0x12345678u || (putaran == 1 && g32(r + 4) == kFeBonus)) continue;
            const uint32_t k = koleksi(c, g32(r + 8));
            if (k && ada.insert(guest_str(g32(g32(k + 24) + 32))).second) g_tokoPilih.push_back(g32(r));
        }
    for (uint32_t r = db, i = 0; i < 200; i++, r += 20) {
        if (g32(r) == 0xFFFFFFFFu || !(g32(r + 12) & 0x20) || g32(r) == 0x12345678u) continue;
        const uint32_t k = koleksi(c, g32(r + 8));
        if (!k) continue;
        std::string n = guest_str(g32(g32(k + 24) + 36));
        for (char &h : n) h = char(toupper(uint8_t(h)));
        for (uint32_t t = 0; t < kJumlahTokoh; t++)
            if (n == kMobilTokoh[t].susunan && game(c, 0x803AB944, tokoh_sidik(c, t))) {   // FindFEPresetCar
                g_tokoTokoh[g32(r)] = t;
                if (std::find(g_tokoPilih.begin(), g_tokoPilih.end(), g32(r)) == g_tokoPilih.end()) g_tokoPilih.push_back(g32(r));
            }
    }
    uint32_t tambah = 0;
    for (uint32_t i = 0; i < kJumlahTambahan; i++) {
        if (kMobilTambahan[i].tidakDijual || ada.count(kMobilTambahan[i].model) || !koleksi(c, kKunciMobil + i)) continue;
        const uint32_t r = game(c, 0x800AF7F0, db);        // CreateNewCarRecord
        if (!r) break;
        p32(r + 4, kFeBonus); p32(r + 8, kKunciMobil + i);
        game(c, 0x800B1D70, r);                            // FECarRecord::Default
        g_tokoPilih.push_back(g32(r)); tambah++;
    }
#ifndef __SWITCH__
    if (g_simToko >= 0) {   // simulasi, perintah skrip "toko N": hanya mobil ke-N di luar car lot asli; mobil lama dijual supaya batas 10 tidak penuh
        std::vector<uint32_t> lain;
        for (uint32_t n : g_tokoPilih) if (const uint32_t r = game(c, 0x800AF3E4, db, n); r && !(g32(r + 12) & 1)) lain.push_back(n);
        static uint32_t kotak; if (!kotak) kotak = teks_baru(c, "        ");
        CpuContext s = *c; c->gpr[8] = ~0u;
        game(c, 0x800BCA64, 0x806039E0, 6002, kotak, ~0u, ~0u); *c = s;
        for (uint32_t r = db, i = 0; i < 200; i++, r += 20)
            if (g32(r) != 0xFFFFFFFFu && (g32(r + 12) & 2) && g32(r) != g32(kotak)) game(c, 0x800B0928, db, g32(r), 0);
        if (g_simToko < int(lain.size())) {
            const uint32_t n = lain[g_simToko], r = game(c, 0x800AF3E4, db, n), k = koleksi(c, g32(r + 8));
            g_tokoPilih = {n};
            host_log("[sim] toko %d/%zu: %s %s", g_simToko, lain.size(), guest_str(g32(g32(k + 24) + 36)).c_str(), guest_str(g32(g32(k + 24) + 32)).c_str());
        }
    }
#endif
    host_log("[cheat] toko: %zu mobil, %u di antaranya tambahan, %zu mobil tokoh", g_tokoPilih.size(), tambah, g_tokoTokoh.size());
}
ASLI(80417014)
SKIP(80417014, "FECarSelectStateManager::BuildCarList", ([](CpuContext *x) {
    const uint32_t ini = x->gpr[3];
    const bool toko = config().semua_mobil && g32(ini + 8) == 4 && (g32(ini + 196) & 0xFFFF) == 1;
    if (toko) { toko_susun(x); g_tokoBuka = g_tokoSusun = true; }
    __real_func_80417014(x);
    g_tokoSusun = false;
}(c)))
ASLI(804159B8)
SKIP(804159B8, "~FECarSelectStateManager", ([](CpuContext *x) { __real_func_804159B8(x); if (g_tokoBuka) { g_tokoBuka = false; toko_bersih(x); } }(c)))
ASLI(800B2890)
extern "C" void __wrap_func_800B2890(CpuContext *c) {      // FECarRecord::MatchesFilter(this, saringan)
    if (!g_tokoSusun) return __real_func_800B2890(c);
    const uint32_t r = c->gpr[3], s = c->gpr[4];
    c->gpr[3] = (s & g32(r + 12) & 0xFFFF0000u) && std::find(g_tokoPilih.begin(), g_tokoPilih.end(), g32(r)) != g_tokoPilih.end();
}
ASLI(800B9490)
extern "C" void __wrap_func_800B9490(CpuContext *c) { if (g_tokoSusun) c->gpr[3] = 1; else __real_func_800B9490(c); }   // UnlockSystem::IsCarUnlocked

static uint32_t nama_mobil(CpuContext *c, uint32_t i) {
    static uint32_t teks[kJumlahTambahan];
    if (!teks[i]) teks[i] = teks_baru(c, kMobilTambahan[i].nama);
    return teks[i];
}
// Mobil tambahan tidak punya logo nama: namanya ditulis di baris TIER. (911TURBO, MAZDA3SPORT, dan COPMIDSIZEINT di disc hanya
// berisi model kosong, jadi tidak dijual.)
ASLI(8040C94C)
SKIP(8040C94C, "FeCarSelect::RefreshCarInfo", ([](CpuContext *x) {
    const uint32_t ini = x->gpr[3], pilihan = x->gpr[4];
    __real_func_8040C94C(x);
    const uint32_t p = pilihan ? profil_pemain(x) : 0, r = p ? game(x, 0x800AF3E4, p + 564, g32(pilihan + 8)) : 0;   // GetCarRecordByHandle
    const uint32_t i = r ? g32(r + 8) - kKunciMobil : ~0u;
    const int t = r && g_tokoBuka ? tokoh_cari(g32(r)) : -1;
    if (i >= kJumlahTambahan && t < 0) return;
    static uint32_t bentuk; if (!bentuk) bentuk = teks_baru(x, "%s");
    game(x, 0x8019C0F4, g32(ini + 12), 0x1D3713, bentuk, t >= 0 ? tokoh_teks(x, t, true) : nama_mobil(x, i));   // FE::String::Printf
}(c)))
// nomor teks = kunci mobil, dijawab di pencari teks game
ASLI(800B21A8)
extern "C" void __wrap_func_800B21A8(CpuContext *c) {      // FECarRecord::GetNameHash
    const uint32_t k = g32(c->gpr[3] + 8);
    if (k - kKunciMobil < kJumlahTambahan) c->gpr[3] = k; else __real_func_800B21A8(c);
}
ASLI(801B8584)
extern "C" void __wrap_func_801B8584(CpuContext *c) {      // SearchForString(nomor teks)
    const uint32_t i = c->gpr[3] - kKunciMobil;
    if (i >= kJumlahTambahan) return __real_func_801B8584(c);
    c->gpr[3] = nama_mobil(c, i);
}

// ---------------- uang, dan pembersihan berkala ----------------
static void curang_frame(CpuContext *c) {
    static uint32_t n; n++;
    const uint32_t p = n % 60 == 0 || config().uang >= 0 ? profil_pemain(c) : 0;
    if (!p) return;
    if (config().uang >= 0 && g32(p + 0x24318) != uint32_t(config().uang)) p32(p + 0x24318, config().uang);   // CareerSettings (+0x242C0) +88
    if (n % 60 == 0 && !g_tokoBuka) toko_bersih(c);        // sisa di save yang ditulis saat toko terbuka
}
