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
static uint32_t tombol_remote(uint32_t b) {   // bit HostPad (tombol Classic) -> bit Wii Remote / Nunchuk
    static const struct { uint32_t dari, ke; } T[] = {
        {0x0001, 0x0008}, {0x4000, 0x0004}, {0x0002, 0x0001}, {0x8000, 0x0002},   // D-pad atas, bawah, kiri, kanan
        {0x0010, 0x0800}, {0x0040, 0x0400}, {0x0008, 0x0200}, {0x0020, 0x0100},   // A, B, X = 1, Y = 2
        {0x0400, 0x0010}, {0x1000, 0x1000},                                       // +, -
        {0x0080, 0x2000}, {0x2000, 0x4000}};                                      // ZL = Z, L = C; ZR dan R: pad_nilai
    uint32_t r = 0;
    for (const auto &t : T) if (b & t.dari) r |= t.ke;
    return r;
}

static void kpad_read(CpuContext *c) {
    const uint32_t chan = c->gpr[3], at = c->gpr[4];
    if (chan != 0 || !at || (int32_t)c->gpr[5] < 1) { c->gpr[3] = 0; return; }
    HostPad p;
    host_pad_get(&p);
    static uint32_t prev;
    static int calls, logged;
    const uint32_t kini = tombol_remote(p.buttons), trig = kini & ~prev, release = prev & ~kini;
    prev = kini;
    if (!calls++) host_log("[pad] game membaca kontroler (Wii Remote + Nunchuk)");
    if (trig && logged < 40) { logged++; host_log("[pad] tombol 0x%04X pada bacaan ke-%d", trig, calls); }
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

// Mengemudi, susunan kontroler nomor 4 (bawaan, lihat hooks.inc). Pemetaan game (ATTRIBUTES.BIN, kelas controller):
// GAS = RC_PITCH_REVERSE, BRAKE = RC_PITCH, HANDBRAKE = NC_PITCH, stik Nunchuk = setir, A = speedbreaker, B = nitro,
// C = kru, D-pad kiri/kanan = gigi, atas = kamera, bawah = lihat belakang, - = pulihkan mobil.
// Nilai kemiringan diisi langsung sesudah GameDevice::FetchValues, jadi gas dan rem bisa ditekan bersamaan.
// Nomor = urutan di device_infos (80557A70).
static void pad_nilai(uint32_t dev) {
    const uint32_t nilai = MemoryInline::Read32Slow(dev + 28);
    if (!nilai || MemoryInline::Read32Slow(dev + 32) != 0) return;
    HostPad p;
    host_pad_get(&p);
    auto isi = [&](int n, bool b) { MemoryInline::Write32Slow(nilai + n * 4, float_bits(b ? 1.0f : 0.0f)); };
    isi(27, p.buttons & 0x0004);      // ZR = gas
    isi(25, p.buttons & 0x0080);      // ZL = rem / mundur
    isi(5, p.buttons & 0x0200);       // R = rem tangan
}
