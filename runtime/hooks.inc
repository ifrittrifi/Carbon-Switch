// Fungsi SDK dan game yang diganti atau dicatat (lewat -Wl,--wrap). Nama dan alamat dari carbon-simbol.txt.
TRACE(80500964, "OSExceptionInit")
TRACE(80505F14, "__OSInterruptInit")
TRACE(80508618, "__OSThreadInit")
// perpindahan thread (threads.inc)
ASLI(80508E80)
SKIP(80508E80, "OSCreateThread", (thread_forget(c->gpr[3]), __real_func_80508E80(c)))
extern "C" void __wrap_func_8050258C(CpuContext *c) { thread_save_context(c); }
extern "C" void __wrap_func_8050260C(CpuContext *c) { thread_load_context(c); }
// tempat menyela thread yang berputar tanpa tidur (vi.inc)
ASLI(80505ECC)
extern "C" void __wrap_func_80505ECC(CpuContext *c) { __real_func_80505ECC(c); sela(c); }   // OSRestoreInterrupts
ASLI(80513534)
extern "C" void __wrap_func_80513534(CpuContext *c) { sela(c); __real_func_80513534(c); }   // VIGetRetraceCount: eWaitRetrace berputar di sini
ASLI(80432190)
extern "C" void __wrap_func_80432190(CpuContext *c) { sela(c); __real_func_80432190(c); }   // SYNCTASK_run: putaran tunggu pustaka EA (pemutar film)
// disc
SKIP(80497788, "DVDReadAsyncPrio", dvd_read_async(c))
#ifndef __SWITCH__   // simulasi: nama berkas di dalam arsip ZZDATA (DisculatorDriver::Open)
ASLI(80298A18)
extern "C" void __wrap_func_80298A18(CpuContext *c) {
    const std::string n = guest_str(c->gpr[4]);
    __real_func_80298A18(c);
    host_log("[buka] %s%s", n.c_str(), c->gpr[3] == 0xFFFFFFFFu ? " (tidak ada)" : "");
}
#endif
#ifndef __SWITCH__   // simulasi: perintah skrip "ai 1" membuat AI bawaan game menyetir mobil pemain (AIVehicleHuman::SetAiControl)
int g_simAi;
int g_simHeat;           // perintah skrip "heat N": pengejaran polisi di tingkat N (1-5) lewat fungsi game sendiri
uint32_t g_simPanggil;   // perintah skrip "panggil ALAMAT": jalankan fungsi game tanpa argumen, sekali
ASLI(80039490)
extern "C" void func_8003B6CC(CpuContext *);
extern "C" void __wrap_func_80039490(CpuContext *c) {
    const uint32_t ini = c->gpr[3];
    if (MemoryInline::Read8Slow(ini + 664) != uint32_t(g_simAi)) {
        const double f1 = c->fpr[1].d;
        c->gpr[4] = g_simAi; func_8003B6CC(c);
        c->gpr[3] = ini; c->fpr[1].d = f1;
        host_log("[sim] AI menyetir mobil pemain: %d", g_simAi);
    }
    __real_func_80039490(c);
    if (g_simHeat) {
        p32(c->gpr[13] - 16788, 0);                           // ICopMgr::mDisableCops: cerita awal karier mematikan polisi
        static int hitung;
        const float h = gf(ini + 540);
        if (hitung++ % 300 == 0) host_log("[sim] heat mobil pemain %.2f, polisi di dunia %d dari %d", h, int(g32(g32(c->gpr[13] - 11780) - 76 + 140)), int(g32(g32(c->gpr[13] - 11780) - 76 + 132)));
        if (getenv("SIM_KEBAL")) { const double f1 = c->fpr[1].d; c->fpr[1].d = 0; game(c, 0x8000E8EC, g32(c->gpr[13] - 11780) - 76); c->fpr[1].d = f1; }   // SetAllBustedTimers: tidak pernah tertangkap (mobil harus tetap jalan)
        if (h >= 0 && h <= 10 && int(h) != g_simHeat) { const double f1 = c->fpr[1].d; c->fpr[1].d = g_simHeat; game(c, 0x80036244, ini); c->fpr[1].d = f1; }   // AIPerpVehicle::SetHeat
    }
    if (static int lalu; g_simHeat != lalu) { lalu = g_simHeat; if (lalu) { host_log("[sim] heat %d", lalu); ios_reply(c, 0x80259314, uint32_t(lalu), 0); } }   // Game_ForcePursuitStart
    if (const uint32_t a = g_simPanggil) { g_simPanggil = 0; host_log("[sim] panggil 0x%08X", a); ios_reply(c, a, 0, 0); }
}
#endif
#ifndef __SWITCH__
ASLI(80240EBC)
extern "C" void __wrap_func_80240EBC(CpuContext *c) { __real_func_80240EBC(c); if (g_simHeat) c->fpr[1].d = c->fpr[1].p1 = g_simHeat; }   // GCareer::GetCareerMaxHeat (awal karier hanya 2)
#endif
// pemetaan kontroler per aksi (pad.inc)
ASLI(8028BF08)
SKIP(8028BF08, "InputMapping::InputMapping", ([](CpuContext *x) {
    const uint32_t sp = x->gpr[1], baru = sp - 0x80;          // tempat catatan sementara di tumpukan game
    MemoryInline::Write32Slow(baru, sp);
    x->gpr[1] = baru; g_petaDev = x->gpr[4]; g_petaArea = baru + 0x20; g_petaBuka = true; g_petaHud = g_petaGas = g_petaTambah = false;
    __real_func_8028BF08(x);
    g_petaBuka = false; x->gpr[1] = sp;
}(c)))
ASLI(8028A2B8)
SKIP(8028A2B8, "getActionIDString", ([](CpuContext *x) { __real_func_8028A2B8(x); peta_aksi(x->gpr[3]); }(c)))
ASLI(8007E768)
extern "C" void __wrap_func_8007E768(CpuContext *c) { __real_func_8007E768(c); c->gpr[3] = peta_jumlah(c->gpr[3]); }   // Attribute::GetLength (sering dipanggil: tanpa jejak)
ASLI(801A9CD4)
SKIP(801A9CD4, "Attribute::Get<ControllerDataRecord>", ([](CpuContext *x) { __real_func_801A9CD4(x); x->gpr[3] = peta_catatan(x->gpr[3]); }(c)))
SKIP(8049B4A4, "DVDGetDriveStatus", c->gpr[3] = 0)
SKIP(8049B8E8, "DVDCancel", ([](CpuContext *x) { while (dvd_deliver(x)) {} x->gpr[3] = 0; }(c)))
// susunan kontroler bawaan: nomor 4 (stik mengemudi, kemiringan remote untuk gas dan rem); pad.inc mengirimnya dari gamepad
ASLI(800C7360)
SKIP(800C7360, "DALOptions::GetDefaultInt", ([](CpuContext *x) { const uint32_t id = x->gpr[4], ke = x->gpr[5]; __real_func_800C7360(x); if (id == 5033) MemoryInline::Write32Slow(ke, 3); }(c)))
// Save membawa susunan kontrolernya sendiri. Susunan 0-2 untuk memiringkan Wii Remote: setir dibulatkan ke 10-14 tingkat, penuh di
// 60-80% stik, dan dikurangi di laju tinggi, sehingga save dari Wii membuat setir patah-patah. Stik selalu memakai nomor 4 (lurus).
ASLI(800B6960)
extern "C" void __wrap_func_800B6960(CpuContext *c) {      // PlayerSettings::GetControllerAttribs; setelan di save tidak diubah
    const uint32_t s = c->gpr[3], lama = g32(s + 32);
    p32(s + 32, 3);
    __real_func_800B6960(c);
    p32(s + 32, lama);
}
// Pilihan Configuration di menu ikut ditolak: selalu terbaca nomor 4 dan tidak bisa digeser, dengan atau tanpa save.
ASLI(800C8268)
extern "C" void __wrap_func_800C8268(CpuContext *c) { const uint32_t ke = c->gpr[4]; __real_func_800C8268(c); p32(ke, 3); }   // DALOptions::GetControllerConfig
SKIP(800C98C0, "DALOptions::IncControllerConfig", c->gpr[3] = 1)
SKIP(800C8EA4, "DALOptions::SetControllerConfig", c->gpr[3] = 1)
ASLI(8028D71C)
SKIP(8028D71C, "GameDevice::FetchValues", ([](CpuContext *x) { const uint32_t dev = x->gpr[3]; __real_func_8028D71C(x); pad_nilai(dev); curang_frame(x); }(c)))
ASLI(8018A744)
SKIP(8018A744, "WorldMap::UpdateAnalogInput", (g_petaTerlihat = g_retrace, __real_func_8018A744(c)))
ASLI(80196A74)
SKIP(80196A74, "FEWorldViewMenuScreen::UpdateCursor", (g_petaTerlihat = g_retrace, __real_func_80196A74(c)))
// setelan konsol: layar 16:9
SKIP(8050E2E4, "SCGetAspectRatio", c->gpr[3] = 1)
// Kamera layar lebar: faktor lebar bawaan game 1,27 (rasio 1,693), sehingga model 3D melebar 5% di layar 16:9. Yang tepat 4/3.
// Bidang pemotong objek dihitung game dari matriks yang sama, jadi tepi kiri dan kanan ikut melebar.
ASLI(8016D0B8)
extern "C" void __wrap_func_8016D0B8(CpuContext *c) {          // __InitRenderMode
    __real_func_8016D0B8(c);
    const uint32_t atur = g32(c->gpr[13] - 14188);         // sImageAdj: lebar kamera, tinggi kamera, skala 2D
    if (atur && fabsf(gf(atur) - 1.27f) < 0.001f) { pf(atur, 4.0f / 3.0f); host_log("[layar] rasio kamera 1.693 -> 1.778"); }
}
// Blur kecepatan (eMotionBlurEffect, cara gambar 103): salinan layar ditumpuk dua lapis dalam segi empat yang sedikit lebih kecil
// dari layar, sehingga di tepi tersisa pita tanpa blur (di TV lama tertutup bingkai). Segi empatnya dilebarkan sampai tepi layar;
// skala gambarnya tetap, sisanya mengulang piksel tepi. ePoly: 4 titik (x, y, z, -) lalu 4 pasang uv.
ASLI(8016BEE4)
extern "C" void __wrap_func_8016BEE4(CpuContext *c) {      // eViewPlatInterface::Render(ePoly, TextureInfo, cara)
    const uint32_t p = c->gpr[4], sasaran = c->gpr[6] == 103 ? g32(c->gpr[3] + 80) : 0;
    if (sasaran && g32(sasaran + 20) == 640 && g32(sasaran + 24) == 480) {   // bukan layar terbagi
        for (int k = 0; k < 2; k++) {                      // k = 0: x dan u, k = 1: y dan v
            const uint32_t b = p + 32 + 4 * k, u1 = p + 80 + 4 * k;            // titik ketiga = sudut seberang
            const float penuh = k ? 480.0f : 640.0f, x0 = gf(p + 4 * k), x1 = gf(b), t0 = gf(p + 64 + 4 * k), t1 = gf(u1);
            if (!(x1 > x0) || (x0 <= 0 && x1 >= penuh)) continue;
            const float r = (t1 - t0) / (x1 - x0), n0 = std::min(x0, 0.0f), n1 = std::max(x1, penuh), s0 = t0 + (n0 - x0) * r, s1 = t1 + (n1 - x1) * r;
            for (int i = 0; i < 4; i++) {
                const bool jauh = k ? i >= 2 : i == 1 || i == 2;
                pf(p + 16 * i + 4 * k, jauh ? n1 : n0); pf(p + 64 + 8 * i + 4 * k, jauh ? s1 : s0);
            }
        }
    }
    __real_func_8016BEE4(c);
}
// Gambar 2D menu (FERender): ukurannya dibuat untuk TV lama yang tepinya tertutup bingkai. Di layar 16:9 penuh yang terlihat
// adalah x -144,4..786 dan y -23,7..510,5 (satuan menu), sehingga lapisan gelap penuh layar meninggalkan pita terang di tepi,
// dan kursor ketik yang diparkir di atas layar masih kelihatan. (Bingkai hitam peta kota dibiarkan: menutupi ujung gambar peta.)
ASLI(8016BEE0)
extern "C" void __wrap_func_8016BEE0(CpuContext *c) {      // eViewPlatInterface::FERender(ePoly, TextureInfo, cara)
    const uint32_t p = c->gpr[4];
    const float x0 = gf(p), y0 = gf(p + 4), x1 = gf(p + 32), y1 = gf(p + 36), lebar = x1 - x0;
    if (y0 == -39 && y1 == -21 && lebar == 3) return;      // kursor ketik
    if (lebar >= 880) {
        const float batas[2][4] = {{-145, 787, -150, 792}, {-24, 511, -30, 516}};
        for (int k = 0; k < 2; k++) {
            const float a = k ? y0 : x0, b = k ? y1 : x1;
            if (k && b - a < 400) continue;
            const float n0 = a > batas[k][0] && a < batas[k][0] + 45 ? batas[k][2] : a, n1 = b < batas[k][1] && b > batas[k][1] - 45 ? batas[k][3] : b;
            if (n0 == a && n1 == b) continue;
            for (int i = 0; i < 4; i++) pf(p + 16 * i + 4 * k, (k ? i >= 2 : i == 1 || i == 2) ? n1 : n0);   // teksturnya ikut meregang (paling banyak 3%)
        }
    }
    __real_func_8016BEE0(c);
}
// grafis
TRACE(804A1C9C, "GXInit")
ASLI(804A56F4)
SKIP(804A56F4, "GXCopyDisp", (__real_func_804A56F4(c), gx_flush()))
ASLI(804A4644)
SKIP(804A4644, "GXSetDrawDone", (__real_func_804A4644(c), gx_selesai_pasang()))
ASLI(804A4584)
SKIP(804A4584, "GXSetDrawSync", (gx_token_tulis(c->gpr[3] & 0xFFFF), __real_func_804A4584(c)))
SKIP(804A4638, "GXReadDrawSync", c->gpr[3] = gx_token_baca())
// display list yang direkam game sendiri (kabut cakrawala, bola pantulan)
static uint32_t g_dlKe, g_dlMuat;
ASLI(804A7C20)
SKIP(804A7C20, "GXBeginDisplayList", (g_dlKe = c->gpr[3], g_dlMuat = c->gpr[4], __real_func_804A7C20(c), gx_rekam_mulai()))
ASLI(804A7CD0)
SKIP(804A7CD0, "GXEndDisplayList", ([](CpuContext *x) { const uint32_t n = gx_rekam_selesai(g_dlKe, g_dlMuat); __real_func_804A7CD0(x); x->gpr[3] = n; }(c)))
// akhir frame: aslinya berputar membaca penanda yang diisi interupsi GPU (gxsync.inc)
SKIP(8016E5F4, "eWaitDrawDone", gx_selesai_tunggu(c))
// suara: chip DSP tidak ada, pencampurannya di ax.inc
SKIP(80501C44, "__OSInitAudioSystem", (void)0)
SKIP(8045FBAC, "__AI_SRC_INIT", (void)0)
SKIP(80461C30, "__AXOutInitDSP", (void)0)
// Mesin suara dimulai ulang saat masuk ke kota: aslinya tidur sampai DSP melapor berhenti. Di sini cukup hentikan pencampuran;
// __AXOutInit berikutnya menyalakan lagi __AXOutDspReady.
SKIP(80461F10, "__AXOutQuit", (MemoryInline::Write32Slow(0x806FB38C, 0), MemoryInline::Write32Slow(kAXSiap, 0)))
extern "C" void __wrap_func_8045F868(CpuContext *c) { g_aiAlamat = c->gpr[3] & 0x3FFFFFFF; g_aiPanjang = c->gpr[4]; }   // AIInitDMA
// IOS
SKIP(804F9624, "IOS_Open", c->gpr[3] = ios_open_path(c->gpr[3]))
SKIP(804F950C, "IOS_OpenAsync", ios_open_async(c))
SKIP(804F9804, "IOS_Close", ios_close(c, false))
SKIP(804F9744, "IOS_CloseAsync", ios_close(c, true))
SKIP(804F9FBC, "IOS_Ioctl", ios_ioctl(c))
SKIP(804F9E84, "IOS_IoctlAsync", ios_ioctl_async(c))
SKIP(804FA30C, "IOS_Ioctlv", ios_ioctlv(c))
SKIP(804FA228, "IOS_IoctlvAsync", ios_ioctlv_async(c))
SKIP(804F98AC, "IOS_ReadAsync", ios_rw(c, true, false))
SKIP(804F99AC, "IOS_Read", ios_rw(c, false, false))
SKIP(804F9AB4, "IOS_WriteAsync", ios_rw(c, true, true))
SKIP(804F9BB4, "IOS_Write", ios_rw(c, false, true))
SKIP(804F9D9C, "IOS_Seek", ios_seek(c))
SKIP(804F9CBC, "IOS_SeekAsync", ios_seek_async(c))
// Wii Remote: Bluetooth tidak ada; Wii Remote + Nunchuk selalu terpasang di kanal 1 (pad.inc)
SKIP(805173DC, "WUDInit", c->gpr[3] = 0)
SKIP(80548F3C, "WPADGetStatus", c->gpr[3] = 3)   // WPAD_STATE_SETUP; KPADInit menunggunya
SKIP(8054A39C, "WPADProbe", wpad_probe(c))
SKIP(8054A4F8, "WPADSetDataFormat", c->gpr[3] = 0)   // perintah Bluetooth: penampungnya tidak pernah dibuat
SKIP(8054C564, "WPADControlDpd", c->gpr[3] = 0)
SKIP(8054A5A8, "WPADGetInfoAsync", c->gpr[3] = uint32_t(-1))
SKIP(8054675C, "KPADRead", kpad_read(c))
SKIP(8054A744, "WPADControlMotor", (void)0)
SKIP(8050BB74, "PADInit", c->gpr[3] = 1)
SKIP(8050BCD0, "PADRead", ([](CpuContext *x) {   // kontroler GameCube: tidak ada
    for (uint32_t i = 0; i < 48; i++) MemoryInline::Write8Slow(x->gpr[3] + i, i % 12 == 10 ? 0xFF : 0);
    x->gpr[3] = 0;
}(c)))
// pesan game: OSReport dicatat sekali tiap jenis (di Wii eceran tidak tampil di mana pun)
static void pesan_game(const char *jenis, uint32_t fmt, uint32_t lr) {
    static uint32_t sudah[60], n;
    for (uint32_t i = 0; i < n; i++)
        if (sudah[i] == fmt) return;
    if (n >= 60) return;
    sudah[n++] = fmt;
    std::string teks = guest_str(fmt);
    for (char &ch : teks)
        if (ch == '\n' || ch == '\r') ch = ' ';
    host_log("[game] %s lr=0x%08X: %s", jenis, lr, teks.c_str());
}
SKIP(80502B58, "OSReport", pesan_game("OSReport", c->gpr[3], c->lr))
SKIP(804649FC, "PPCHalt", (host_log("[galat] PPCHalt lr=0x%08X", c->lr), thread_report(c->gpr[1]), host_guest_halt()))
