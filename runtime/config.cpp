// Membaca config.ini di folder NRO; dibuat otomatis bila belum ada.
#include "config.h"
#include "host.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>

// Bagian cheat; ditambahkan juga ke config.ini lama yang belum memilikinya.
static const char *const kCheat =
    "\n[cheat]\n"
    "# uang: angka = jumlah uang yang selalu terisi, false = mati\n"
    "cash = false\n"
    "# regen: angka = persen dari penuh yang terisi tiap 0.1 detik (10 = 10%), false = mati\n"
    "regen_nitrous = false\nregen_speedbreaker = false\nregen_crew = false\n"
    "# true = semua mobil dijual di car lot, termasuk mobil lalu lintas dan polisi\n"
    "all_cars_in_carlot = false\n"
    "# pengali poin drift, 1 = asli\n"
    "drift_multiplier = 1\n"
    "# true = lawan balapan bodoh\n"
    "idiot_ai = false\n";
static const char *const kKontrol =
    "\n[controls]\n"
    "# kepekaan setir stik kiri: low = penuh di 80% stik, medium = 70%, high = 60%\n"
    "steer_sensitivity = medium\n";
static int angka(const char *v, int mati, int besar) { return *v >= '0' && *v <= '9' ? int(std::min(atoll(v), (long long)besar)) : mati; }
static bool ya(const char *v) { return !strcmp(v, "1") || !strcmp(v, "true"); }

static Config muat() {
    Config c;
    const std::string path = nfs_path("config.ini");
    if (FILE *f = fopen(path.c_str(), "r")) {
        char b[256], k[64], v[64];
        bool cheat = false, kontrol = false;
        while (fgets(b, sizeof b, f)) {
            if (char *p = strchr(b, '#')) *p = 0;
            if (strstr(b, "[cheat]")) cheat = true;
            if (strstr(b, "[controls]")) kontrol = true;
            if (sscanf(b, " %63[a-z_] = %63s", k, v) != 2) continue;
            if (!strcmp(k, "resolution")) c.resolusi = std::clamp(atoi(v), 0, 3);
            else if (!strcmp(k, "profil")) c.profil = ya(v);
            else if (!strcmp(k, "steer_sensitivity")) c.peka_setir = !strcmp(v, "low") ? 0 : !strcmp(v, "high") ? 2 : 1;
            else if (!strcmp(k, "cash")) c.uang = angka(v, -1, 999999999);
            else if (!strcmp(k, "regen_nitrous")) c.regen_nitro = angka(v, 0, 100);
            else if (!strcmp(k, "regen_speedbreaker")) c.regen_speedbreaker = angka(v, 0, 100);
            else if (!strcmp(k, "regen_crew")) c.regen_kru = angka(v, 0, 100);
            else if (!strcmp(k, "all_cars_in_carlot") || !strcmp(k, "all_cars")) c.semua_mobil = ya(v);
            else if (!strcmp(k, "drift_multiplier")) c.kali_drift = std::max(angka(v, 1, 1000), 1);
            else if (!strcmp(k, "idiot_ai")) c.ai_bodoh = ya(v);
        }
        fclose(f);
        if (!cheat && (f = fopen(path.c_str(), "a"))) { fputs(kCheat, f); fclose(f); }
        if (!kontrol && (f = fopen(path.c_str(), "a"))) { fputs(kKontrol, f); fclose(f); }
    } else if ((f = fopen(path.c_str(), "w"))) {
        fprintf(f, "[video]\n# 1 = asli Wii (paling ringan), 2 = 2x (bawaan), 3 = 3x, 0 = ikut layar (2 handheld, 3 dock)\nresolution = %d\n", c.resolusi);
        fputs(kCheat, f);
        fputs(kKontrol, f);
        fclose(f);
    }
    host_log("[config] resolution=%d profil=%d steer_sensitivity=%d", c.resolusi, c.profil, c.peka_setir);
    host_log("[config] cheat: cash=%d regen_nitrous=%d regen_speedbreaker=%d regen_crew=%d all_cars_in_carlot=%d drift_multiplier=%d idiot_ai=%d",
             c.uang, c.regen_nitro, c.regen_speedbreaker, c.regen_kru, c.semua_mobil, c.kali_drift, c.ai_bodoh);
    return c;
}
const Config &config() {
    static const Config c = muat();
    return c;
}
