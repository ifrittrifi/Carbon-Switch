# Carbon-Switch

Port Need for Speed: Carbon (Wii, USA) ke Nintendo Switch lewat rekompilasi statis.
Acuan: Rune-Frontier, Inazuma-Switch, dan Basara2-Switch. Perender: MesaBO2-Switch.
**Repo ini harus tetap private: akan berisi kode game.**

Status: di simulasi PC jalan dari boot sampai career: alias dan save, prolog, test drive, kejaran polisi, peta wilayah,
dan balapan bintang pertama sampai menang. NRO belum pernah dibangun; di Switch belum pernah diuji.

Kontrol dipasang per aksi game di `runtime/pad.inc` (tabel `kAksi`), sama untuk semua susunan kontroler; aksi yang tidak ada di tabel dilepas.

| Balapan / jelajah | | Menu / garasi | |
|---|---|---|---|
| B | gas | B | pilih |
| Y | rem, mundur | X | kembali |
| Stik kiri | setir | Y | jual mobil, tambah lapisan vinil, hapus huruf |
| R | rem tangan | Stik kanan | putar kamera mobil |
| L | nitro | ZR | Showcase |
| A | speedbreaker | D-pad | sorotan |
| X | kru | L | kurangi heat, zoom |
| Stik kanan bawah | lihat belakang | R | tambah impound strike, zoom |
| ZR / ZL | gigi naik / turun | + | selesai, daftar cepat, keranjang |
| R3 | ganti kamera | A | ulangi balapan, hapus SMS, hapus lapisan vinil, Territory Control, Career Controls, setelan bawaan (O di PS2) |
| - / + | pulihkan mobil / jeda | Stik kiri | penunjuk peta kota |
| D-pad atas / kiri / kanan | masuk toko atau balapan / peta kota / SMS | | |

| Berkas | Guna |
|---|---|
| `main.dol`, `carbon.yml`, `carbon-map.txt` | kode game, setelan dan peta fungsi untuk penerjemah |
| `carbon-simbol.txt` | nama semua fungsi dan variabel, dari `NfsMWRelease.elf` di disc (`tools/dari_elf.py`) |
| `runtime/` | pengganti perangkat Wii; `alamat.h` dan `hooks.inc` berisi alamat khusus game ini |
| `sim/`, `tools/sim_lokal.sh` | simulasi PC |
| `tools/ambil_data.sh`, `ambil_uji.py` | Termux: ekstrak RVZ, kemas data uji dari `ZDIR.BIN`/`ZZDATA*.BIN` |

Workflow (semua manual): `full-build`, `no-cache-build`, `translate`.
