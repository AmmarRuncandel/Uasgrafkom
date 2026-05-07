# Simulasi 3D Memasak Indomie Interaktif Berbasis OpenGL

Proyek ini adalah simulasi 3D interaktif untuk alur memasak Indomie secara sekuensial: menyalakan kompor, merebus air, memasukkan mi, hingga penyajian akhir. Implementasi awal dibangun dengan C++17, CMake, dan Modern OpenGL 3.3 Core Profile, dengan fondasi untuk Phong Lighting, Particle System, texture mapping, dan loading model 3D melalui Assimp.

## Fitur Awal

- Render loop minimal dengan window OpenGL kosong.
- Fondasi arsitektur clean untuk pengembangan state-driven animation.
- Struktur awal yang siap dikembangkan ke lighting, objek 3D, dan efek partikel.

## Build

Pastikan dependensi dasar seperti GLFW dan GLAD tersedia di folder `vendor/`.

```bash
cmake -S . -B build
cmake --build build
```

Setelah build berhasil, jalankan executable `IndomieSim` dari folder output build Anda.

## Kontrol

| Tombol | Fungsi |
| --- | --- |
| `W` / `A` / `S` / `D` | Navigasi kamera |
| `Space` | Lanjut ke tahap memasak berikutnya |
| `1` / `2` / `3` / `4` | Akses cepat tahap simulasi |
| `Esc` | Keluar dari aplikasi |

## Kredit Pengembang

Kelompok 66:

- Muhammad Adryan Suryaman
- Yogi Nugraha
- Muhammad Ziya Pasya Alghifari
- Muhammad Ammar Luthfi Azzufar
