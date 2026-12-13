# DOTA 2 - Courier Delivery Simulator (C++ & Modern Web Visualizer)

Proyek Tugas Besar Mata Kuliah Struktur Data: **Replikasi Mekanik Courier Delivery dari DOTA 2**.
Program mengimplementasikan backend komputasi struktur data menggunakan **C++ murni (Manual ADT)** dengan antarmuka grafis interaktif berbasis **Website (HTML5, CSS3, JavaScript, SVG, Web Audio API)** yang dihubungkan melalui REST API.

---

## 🏛️ Arsitektur Sistem

```text
[ FRONTEND WEB (HTML5 / CSS3 / Vanilla JS) ]
   ├── SVG Minimap DOTA 2 (Rendering Graph & Animasi Jalur Kurir)
   ├── Web Audio API (Sound effects: Horn, Gold, Delivery Chime)
   └── Interactive Panels (Pilih Hero, Beli Item, Cancel Order, Riwayat)
                      ▲
                      │  REST API (HTTP GET & POST / JSON)
                      ▼
[ BACKEND ENGINE (C++17 Standalone Server - Port 8080) ]
   ├── Manual ADT Queue (Antrean Pemesanan Item & Priority Triage)
   ├── Manual ADT Weighted Graph (Peta Pangkalan, Tower, River, & Secret Shop)
   ├── Algoritma Dijkstra & BFS (Rute Jarak Terpendek & Pembanding Hop)
   └── SQLite3 Database (Penyimpanan Status Pertandingan, Antrean, & Riwayat)
```

---

## 🛠️ Pemetaan Struktur Data & Algoritma (Wajib Tugas Besar)

### 1. Struktur Data Linier: **Manual ADT Courier Queue (`src/Queue.h`)**
* **Implementasi:** *Singly Linked List* manual pointer (tanpa `std::queue` atau container bawaan/STL).
* **Fungsi:** Mengelola antrean pengiriman item dari 5 hero tim Radiant (*Shadow Fiend, Anti-Mage, Axe, Rubick, Crystal Maiden*).
* **Fitur Triage Prioritas:** Item darurat seperti *Bottle*, *Healing Salve*, dan *Observer Ward* otomatis diprioritaskan ke barisan depan antrean.
* **Fitur Batal Pesanan:** Mendukung pembatalan pesanan spesifik (`cancelDeliveryOrder`) di posisi manapun di dalam antrean, serta mengembalikan *gold* ke hero.

### 2. Struktur Data Non-Linier: **Manual ADT Dota Map Graph (`src/Graph.h`)**
* **Implementasi:** *Adjacency List* manual pointer (*MapVertexNode* dan *MapEdgeNode*) dengan bobot jarak dalam meter.
* **Waypoints (10 Titik):**
  1. `Radiant Fountain` (Base & Main Shop)
  2. `Radiant Mid T3`
  3. `Radiant Mid T2`
  4. `Radiant Mid T1`
  5. `River Mid` (Clash Zone)
  6. `Top Lane & Secret Shop`
  7. `Bot Lane (Safelane)`
  8. `Roshan Pit`
  9. `Dire Mid T1`
  10. `Dire Fountain`

### 3. Algoritma Graf: **Dijkstra (Utama) & BFS (Pembanding)**
* **Algoritma Dijkstra (`findCourierRouteDijkstra`):** Menghitung rute terpendek berdasarkan akumulasi bobot jarak terkecil (meter) dari posisi kurir ke titik tujuan pengiriman, lengkap dengan estimasi waktu terbang dan urutan relaksasi node (`visitedOut[]`).
* **Algoritma BFS (`findCourierRouteBFS`):** Traversal *Breadth-First Search* (*unweighted shortest hops*) sebagai pembanding jumlah lompatan antar waypoint.

---

## 🎯 8 Fitur Utama yang Tersedia

1. **Memilih Hero Tujuan:** 5 Hero dengan role dan posisi lane berbeda (*Midlaner, Carry, Offlaner, Soft Support, Hard Support*).
2. **Menambahkan Pesanan Item:** Katalog item Dota 2 (*Bottle, Healing Salve, Power Treads, Blink Dagger, Black King Bar, Divine Rapier, dll.*).
3. **Melihat Antrean Pesanan:** Daftar antrean real-time dengan status prioritas dan timestamp.
4. **Membatalkan Pesanan:** Tombol `✖ Batal` pada item antrean yang mengembalikan refund gold ke hero.
5. **Melihat Peta Pengiriman:** Minimap SVG interaktif lengkap dengan sungai, koridor, dan waypoint.
6. **Mencari Rute Menggunakan Dijkstra & BFS:** Fitur *Route Inspector* untuk menguji dan membandingkan rute optimal berbobot (Dijkstra) dengan rute hop minimum (BFS) antar dua titik manapun di peta.
7. **Memproses Pengiriman Kurir:** Tombol `🚀 Terbangkan Kurir` yang menganimasikan kurir terbang melintasi rute optimal Dijkstra menuju lokasi pengiriman secara dinamis.
8. **Melihat Riwayat Pengiriman:** Tabel histori seluruh pengiriman yang berhasil diselesaikan beserta rute yang dilewati.

---

## 🚀 Cara Menjalankan

### A. Menjalankan Website (Default)
1. Buka folder `dota2` di terminal:
   ```powershell
   cd dota2
   .\Dota2Courier.exe
   ```
2. Program C++ akan otomatis mengaktifkan server di `http://localhost:8080` dan **membuka browser Anda secara otomatis**!
3. Anda bisa langsung berinteraksi dengan visualisasi peta SVG dan memesan item untuk hero!

### B. Menjalankan Mode Console Teks Murni (CLI)
Jika dosen atau asisten praktikum menghendaki demo berbasis teks menu:
```powershell
cd dota2
.\Dota2Courier.exe -c
```

### C. Kompilasi Ulang Program
Jika Anda melakukan modifikasi pada kode C++:
```powershell
cd dota2
.\build.bat
```
*(Atau tekan tombol **`Ctrl + Shift + B`** di Visual Studio Code!)*

---

## 📁 Struktur Direktori `dota2/`

```text
dota2/
├── .vscode/
│   └── tasks.json            # Konfigurasi build VS Code
├── src/
│   ├── Queue.h / .cpp        # Manual ADT Queue & Pembatalan Pesanan
│   ├── Graph.h / .cpp        # Manual ADT Weighted Graph, Dijkstra & BFS
│   ├── DotaEngine.h / .cpp   # Engine Game, Hero, Kurir, & Riwayat
│   ├── Database.h / .cpp     # SQLite3 Persistence (Save/Load)
│   ├── HttpServer.h / .cpp   # C++ Native Winsock HTTP/REST API Server
│   └── main.cpp              # Entry Point (Web Server & CLI Fallback)
├── web/
│   ├── Image/                # Aset gambar minimap DOTA 2
│   ├── index.html            # Dashboard Frontend DOTA 2
│   ├── style.css             # Tema DOTA 2 & Styling SVG Minimap
│   └── app.js                # Logika Peta SVG, Animasi Kurir, & Audio API
├── build.bat                 # Script kompilasi g++
├── Dota2Courier.exe          # Executable backend siap jalan
└── README.md
```
