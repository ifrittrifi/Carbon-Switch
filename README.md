# Carbon-Switch

Port Need for Speed: Carbon (Wii, USA) ke Nintendo Switch lewat rekompilasi statis.
Acuan: Rune-Frontier, Inazuma-Switch, dan Basara2-Switch. Perender: MesaBO2-Switch.
**Repo ini harus tetap private: akan berisi kode game.**

Status: tahap simulasi. Boot sampai pembacaan data pertama; NRO belum pernah dibangun.

| Berkas | Guna |
|---|---|
| `main.dol`, `carbon.yml`, `carbon-map.txt` | kode game, setelan dan peta fungsi untuk penerjemah |
| `carbon-simbol.txt` | nama semua fungsi dan variabel, dari `NfsMWRelease.elf` di disc (`tools/dari_elf.py`) |
| `runtime/` | pengganti perangkat Wii; `alamat.h` dan `hooks.inc` berisi alamat khusus game ini |
| `sim/`, `tools/sim_lokal.sh` | simulasi PC |
| `tools/ambil_data.sh`, `ambil_uji.py` | Termux: ekstrak RVZ, kemas data uji dari `ZDIR.BIN`/`ZZDATA*.BIN` |

Workflow (semua manual): `full-build`, `no-cache-build`, `translate`.
