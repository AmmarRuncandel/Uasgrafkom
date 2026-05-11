# Hydrogen Quantum Orbital Visualizer

Visualisasi orbital atom hidrogen berbasis `C++` dan `OpenGL` dengan beberapa mode tampilan:

- visualisasi atom 2D sederhana
- visualisasi gelombang 2D
- visualisasi orbital 3D realtime
- visualisasi orbital 3D berbasis raytracer shader

Project ini cocok digunakan sebagai bahan eksplorasi grafika komputer, visualisasi ilmiah, dan demonstrasi penggunaan `GLFW`, `GLEW`, `GLM`, shader GLSL, serta build system `CMake`.

## Catatan Adaptasi

Repository ini merupakan adaptasi/pengembangan dari project open-source bertema visualisasi atom. Jika repository ini digunakan untuk tugas atau presentasi akademik, atribusi terhadap sumber asal tetap perlu dipertahankan.

## Fitur

- Visualisasi atom 2D berbasis primitive OpenGL
- Visualisasi gelombang 2D dengan perubahan energi partikel
- Visualisasi orbital 3D realtime menggunakan partikel/sphere
- Visualisasi orbital 3D raytraced menggunakan shader fullscreen dan SSBO
- Perubahan bilangan kuantum `n`, `l`, `m` secara langsung melalui keyboard
- Kontrol kamera orbit dengan mouse pada mode 3D
- Script Python pendukung untuk menghasilkan sampel orbital

## Teknologi

- `C++17`
- `OpenGL`
- `GLFW`
- `GLEW`
- `GLM`
- `CMake`
- `vcpkg`
- `Python`, `NumPy`, `SciPy` untuk script pendukung

## Struktur Project

```text
.
├── CMakeLists.txt
├── README.md
├── src
│   ├── atom.cpp
│   ├── wave_atom_2d.cpp
│   ├── atom_realtime.cpp
│   ├── atom_raytracer.cpp
│   └── schrodinger.py
├── build
└── z_saves
```

Keterangan file utama:

- `src/atom.cpp`: simulasi atom 2D sederhana
- `src/wave_atom_2d.cpp`: visualisasi gelombang/orbit 2D
- `src/atom_realtime.cpp`: visualisasi orbital 3D realtime
- `src/atom_raytracer.cpp`: visualisasi orbital 3D raytraced
- `src/schrodinger.py`: generator data orbital berbasis Python

## Prasyarat

Pastikan tools berikut tersedia:

- `CMake`
- `Visual Studio 2022` atau compiler C++ yang kompatibel
- `vcpkg`
- `Python 3` jika ingin menjalankan script pendukung

Dependency C++ yang digunakan:

- `glfw3`
- `glew`
- `glm`

## Build di Windows

Install dependency dengan `vcpkg`:

```powershell
& "C:\vcpkg\vcpkg.exe" install glfw3:x64-windows glew:x64-windows glm:x64-windows
```

Generate project build dengan `CMake`:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
```

Build semua target:

```powershell
cmake --build build --config Release
```

Executable hasil build akan berada di:

```text
build/bin/Release/
```

## Menjalankan Program

Jalankan salah satu executable berikut:

```powershell
.\build\bin\Release\atom_2d.exe
.\build\bin\Release\wave_atom_2d.exe
.\build\bin\Release\atom_realtime.exe
.\build\bin\Release\atom_raytracer.exe
```

## Kontrol

### `atom_realtime.exe` dan `atom_raytracer.exe`

- `W / S`: menambah atau mengurangi nilai `n`
- `E / D`: menambah atau mengurangi nilai `l`
- `R / F`: menambah atau mengurangi nilai `m`
- `T / G`: menambah atau mengurangi jumlah partikel
- drag mouse: memutar kamera
- scroll mouse: zoom in / zoom out

### `wave_atom_2d.exe`

- `W / S`: mengubah energi kecil
- `E / D`: mengubah energi sedang
- `R / F`: mengubah energi besar

### `atom_2d.exe`

- klik kiri mouse: memunculkan gelombang dari posisi klik

## Script Python Pendukung

`src/schrodinger.py` dapat digunakan untuk menghasilkan sampel orbital berbentuk JSON.

Jalankan dengan:

```powershell
python .\src\schrodinger.py
```

Script akan meminta input:

- `n`
- `l`
- `m`
- jumlah sampel partikel

Output akan disimpan ke folder `orbitals/`.

## Catatan Kinerja

- Mode `atom_2d` dan `wave_atom_2d` relatif ringan
- Mode `atom_realtime` cocok untuk eksplorasi interaktif
- Mode `atom_raytracer` lebih berat dan membutuhkan GPU yang lebih baik
- Gunakan jumlah partikel yang moderat terlebih dahulu sebelum menaikkan nilai `N`
