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
    if (const uint32_t a = g_simPanggil) { g_simPanggil = 0; host_log("[sim] panggil 0x%08X", a); ios_reply(c, a, 0, 0); }
}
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
ASLI(8028D71C)
SKIP(8028D71C, "GameDevice::FetchValues", ([](CpuContext *x) { const uint32_t dev = x->gpr[3]; __real_func_8028D71C(x); pad_nilai(dev); curang_frame(x); }(c)))
ASLI(8018A744)
SKIP(8018A744, "WorldMap::UpdateAnalogInput", (g_petaTerlihat = g_retrace, __real_func_8018A744(c)))
ASLI(80196A74)
SKIP(80196A74, "FEWorldViewMenuScreen::UpdateCursor", (g_petaTerlihat = g_retrace, __real_func_80196A74(c)))
// setelan konsol: layar 16:9
SKIP(8050E2E4, "SCGetAspectRatio", c->gpr[3] = 1)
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
// Cahaya per titik: tabel susunan indeks di fungsi game hanya berisi 0,4,12,14,20,28,30 (32 dan 60 khusus). Rangka trailer
// kotak memakai susunan 22, yang aslinya jatuh ke indeks 0 sehingga warnanya sampah memori (bug game asli). Susunan yang tidak
// dikenal disalin ke susunan 30 (semua indeks 16 bit). Bit: 1 = koordinat, 2 = warna, 3 = normal, 4 = posisi 16 bit; 0x80 = ada
// kepala 3 byte dan indeks warna kedua.
static void indeks_16(uint32_t dari, uint32_t ke, uint32_t s, uint32_t n, uint32_t lebihDari, uint32_t lebihKe) {
    const uint32_t lebar[3] = {s >> 4 & 1, s >> 3 & 1, s >> 2 & 1}, uv = s >> 1 & 1;
    for (uint32_t i = 0; i < n; i++) {
        for (const uint32_t l : lebar) {
            MemoryInline::Write16Slow(ke, l ? MemoryInline::Read16Slow(dari) : MemoryInline::Read8Slow(dari));
            dari += 1 + l; ke += 2;
        }
        dari += lebihDari; ke += lebihKe;
        MemoryInline::Write16Slow(ke, uv ? MemoryInline::Read16Slow(dari) : MemoryInline::Read8Slow(dari));
        dari += 1 + uv; ke += 2;
    }
}
static void cahaya(CpuContext *c, void (*asli)(CpuContext *)) {
    const uint32_t f = c->gpr[9], s = f & 63, n = c->gpr[10];
    if (s & 33 || (0x50105011u >> s & 1)) return asli(c);
    static uint32_t ruang;
    constexpr uint32_t kMuat = 16384;
    const uint32_t kepala = f & 0x80 ? 3 : 0, ke = kepala ? 2 : 0;
    if (kepala + n * (8 + ke) > kMuat) return asli(c);
    if (!ruang) ruang = game(c, 0x8029ED78, kMuat);                         // operator new[]
    const uint32_t r8 = c->gpr[8];
    indeks_16(r8 + kepala, ruang + kepala, s, n, kepala ? 1 + (s >> 2 & 1) : 0, ke);
    c->gpr[8] = ruang; c->gpr[9] = (f & ~63u) | 30;
    asli(c);
    c->gpr[8] = r8;
}
// eDataRender::Render: untuk pita tanpa display list, susunan 2,8,10,20,22,26 dibaca dari byte yang salah (indeks 16 bit pada
// alamat ganjil dibulatkan ke bawah; juga bug game asli). Selama dipanggil, pita itu diganti display list yang benar; lebar
// indeksnya harus tetap, karena dipakai bersama pita lain di kelompoknya. Isinya hanya indeks, jadi satu salinan untuk tiap isi.
// eStripEntry (16 byte): 0 alamat, 8 jumlah titik, 12 susunan, 13 jenis, 14 besar display list. eDataRender: 8 pita, 40 jumlah.
static uint32_t pita_dl(CpuContext *c, uint32_t dari, uint32_t s, uint32_t n, uint8_t awal, uint32_t *besar) {
    static std::map<std::string, uint32_t> ada;
    std::string d(3, 0);
    d[0] = char(awal); d[2] = char(n);
    const uint32_t lebar[5] = {s >> 4 & 1, s >> 3 & 1, s >> 2 & 1, s >> 2 & 1, s >> 1 & 1};   // posisi, normal, warna, warna lagi, uv
    for (uint32_t i = 0; i < n; i++)
        for (int k = 0; k < 5; k++) {
            for (uint32_t b = 0; b <= lebar[k]; b++) d += char(MemoryInline::Read8Slow(dari + b));
            if (k != 2) dari += 1 + lebar[k];
        }
    d.resize((d.size() + 31) & ~size_t(31), 0);
    *besar = uint32_t(d.size());
    const auto a = ada.find(d);
    if (a != ada.end()) return a->second;
    const uint32_t ke = (game(c, 0x8029ED78, *besar + 31) + 31) & ~31u;
    for (uint32_t i = 0; i < *besar; i++) MemoryInline::Write8Slow(ke + i, uint8_t(d[i]));
    return ada[d] = ke;
}
ASLI(801719D4)
extern "C" void __wrap_func_801719D4(CpuContext *c) {
    struct Lama { uint32_t pita, alamat, susunan; };
    static std::vector<Lama> lama;
    const uint32_t pita = g32(c->gpr[3] + 8), jumlah = MemoryInline::Read16Slow(c->gpr[3] + 40), t0 = g32(pita + 12), jenis = t0 >> 16 & 255;
    lama.clear();
    if (!(t0 >> 24 & 33) && 0x04500504u >> (t0 >> 24 & 31) & 1 && (jenis == 2 || jenis == 22)) {
        bool perlu = false;
        for (uint32_t i = 0; i < jumlah; i++) perlu |= !(g32(pita + i * 16 + 12) >> 31);
        const uint8_t awal = perlu ? 0x98 | (game(c, 0x8017A478, jenis, t0 >> 24 & 63) & 7) : 0;   // pita + nomor format dari vsModel
        for (uint32_t i = 0, p = pita; i < jumlah && awal; i++, p += 16) {
            const uint32_t t = g32(p + 12);
            if (t >> 31) continue;
            uint32_t besar;
            const uint32_t dl = pita_dl(c, g32(p), t >> 24 & 63, MemoryInline::Read8Slow(p + 8), awal, &besar);
            lama.push_back({p, g32(p), t});
            p32(p, dl); p32(p + 12, (t & 0x7FFF0000u) | 0x80000000u | besar);
        }
    }
    __real_func_801719D4(c);
    for (const Lama &l : lama) { p32(l.pita, l.alamat); p32(l.pita + 12, l.susunan); }
}
ASLI(801733C8)
extern "C" void __wrap_func_801733C8(CpuContext *c) { cahaya(c, __real_func_801733C8); }   // epCalculateSphericalHarmonicsPOS16
ASLI(80173C44)
extern "C" void __wrap_func_80173C44(CpuContext *c) { cahaya(c, __real_func_80173C44); }   // ..._Vinyl
ASLI(80174568)
extern "C" void __wrap_func_80174568(CpuContext *c) { cahaya(c, __real_func_80174568); }   // ...Diffuse
ASLI(80174A8C)
extern "C" void __wrap_func_80174A8C(CpuContext *c) { cahaya(c, __real_func_80174A8C); }   // ...Ambient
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
