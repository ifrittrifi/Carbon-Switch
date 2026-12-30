# Carbon-Switch

Port Need for Speed: Carbon (Wii, USA) ke Nintendo Switch lewat rekompilasi statis.
Acuan: Rune-Frontier, Inazuma-Switch, dan Basara2-Switch. Perender: MesaBO2-Switch.
**Repo ini harus tetap private: akan berisi kode game.**

Status: jalan di Switch sampai balapan (24-30 fps, dibatasi CPU kode game). Di simulasi PC: career sampai balapan bintang pertama menang.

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

Pilihan Configuration di menu Controls dikunci ke nomor 4, dengan atau tanpa save. Kepekaan setir diatur di `config.ini`
bagian `[controls]`: `steer_sensitivity = low` (penuh di 80% stik), `medium` (70%, bawaan), atau `high` (60%).

Cheat di `config.ini` bagian `[cheat]` (kode: `runtime/curang.inc`), semua mati secara bawaan:

| Kunci | Nilai |
|---|---|
| `cash` | jumlah uang yang selalu terisi, `false` = mati |
| `regen_nitrous`, `regen_speedbreaker`, `regen_crew` | persen dari penuh yang terisi tiap 0,1 detik, `false` = mati |
| `all_cars_in_carlot` | `true` = semua mobil dijual di car lot, termasuk mobil lalu lintas dan polisi (tanpa trailer, karavan, dan helikopter) |
| `drift_multiplier` | pengali poin drift, `1` = asli |
| `idiot_ai` | `true` = lawan balapan lambat dan tidak memakai nitro (kru sendiri dan polisi tetap asli) |

| Berkas | Guna |
|---|---|
| `main.dol`, `carbon.yml`, `carbon-map.txt` | kode game, setelan dan peta fungsi untuk penerjemah |
| `carbon-simbol.txt` | nama semua fungsi dan variabel, dari `NfsMWRelease.elf` di disc (`tools/dari_elf.py`) |
| `runtime/` | pengganti perangkat Wii; `alamat.h` dan `hooks.inc` berisi alamat khusus game ini |
| `sim/`, `tools/sim_lokal.sh` | simulasi PC |
| `tools/ambil_data.sh`, `ambil_uji.py` | Termux: ekstrak RVZ, kemas data uji dari `ZDIR.BIN`/`ZZDATA*.BIN` |

Workflow (semua manual): `full-build`, `no-cache-build`, `translate`.

## Optimalisasi dan tampilan

- `runtime/cepat.inc`: pengganti native untuk fungsi game yang paling memakan CPU (cahaya per titik, pengiriman pita ke GPU,
  matriks, checksum, status GX). `runtime/cahaya.inc` dibuat oleh `tools/cahaya_asli.py` dari `main.dol`.
- Di simulasi, perintah skrip `cek 1` menjalankan versi baru dan kode asli berdampingan lalu mencocokkan hasil, memori, dan byte FIFO.
- CPU thread game pada balapan sirkuit di simulasi, jendela 45 detik yang sama: 8.725 ms menjadi 5.317 ms (-39%).
- Rasio kamera 1,693 (bawaan game) menjadi 1,778, dan lapisan blur kecepatan dilebarkan sampai tepi layar.
