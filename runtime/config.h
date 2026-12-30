// Setelan pemain: config.ini di folder NRO, dibuat otomatis bila belum ada.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string>

#ifdef __SWITCH__
#define NFS_DIR "sdmc:/switch/Carbon-Switch"
#else
#define NFS_DIR (getenv("SIM_DIR") ? getenv("SIM_DIR") : ".")
#endif
inline std::string nfs_path(const char *nama) { return std::string(NFS_DIR) + "/" + nama; }

struct Config {
    int resolusi = 2;               // 0 = ikut layar, 1 = 640x528, 2 = 2x, 3 = 3x
    bool profil = false;
    int peka_setir = 1;             // 0 = low, 1 = medium, 2 = high (pad.inc)
    // cheat (curang.inc)
    int uang = -1;                  // -1 = mati
    int regen_nitro = 0, regen_speedbreaker = 0, regen_kru = 0;   // persen dari penuh tiap 0,1 detik; 0 = mati
    int kali_drift = 1;
    bool semua_mobil = false, ai_bodoh = false;
};
const Config &config();             // dibaca sekali
