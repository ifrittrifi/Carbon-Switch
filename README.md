# Carbon-Switch

Port Need for Speed: Carbon (Wii, USA) ke Nintendo Switch lewat rekompilasi statis.
Acuan: Rune-Frontier, Inazuma-Switch, dan Basara2-Switch. Perender: MesaBO2-Switch.
**Repo ini harus tetap private: akan berisi kode game.**

Status: di simulasi PC jalan dari boot sampai career: alias dan save, prolog, test drive, kejaran polisi, peta wilayah,
dan balapan bintang pertama sampai menang. NRO belum pernah dibangun; di Switch belum pernah diuji.

Kontrol mengemudi (susunan 4): ZR gas, ZL rem/mundur, stik kiri setir, R rem tangan, A speedbreaker, B nitro, L kru,
D-pad kiri/kanan gigi, atas kamera, bawah lihat belakang, + jeda, - pulihkan mobil, A+B masuk toko/balapan. Menu: X = 1, Y = 2.

| Berkas | Guna |
|---|---|
| `main.dol`, `carbon.yml`, `carbon-map.txt` | kode game, setelan dan peta fungsi untuk penerjemah |
| `carbon-simbol.txt` | nama semua fungsi dan variabel, dari `NfsMWRelease.elf` di disc (`tools/dari_elf.py`) |
| `runtime/` | pengganti perangkat Wii; `alamat.h` dan `hooks.inc` berisi alamat khusus game ini |
| `sim/`, `tools/sim_lokal.sh` | simulasi PC |
| `tools/ambil_data.sh`, `ambil_uji.py` | Termux: ekstrak RVZ, kemas data uji dari `ZDIR.BIN`/`ZZDATA*.BIN` |

Workflow (semua manual): `full-build`, `no-cache-build`, `translate`.
