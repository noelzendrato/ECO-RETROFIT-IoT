# ECO-RETROFIT IoT
### Production-Aware Energy Monitoring

## 1. Deskripsi Proyek
ECO-RETROFIT merupakan sistem pemantauan konsumsi energi listrik berbasis Internet of Things (IoT) yang mengintegrasikan ESP32, protokol MQTT, dan web dashboard.

Sistem ini dirancang untuk memantau penggunaan energi listrik serta menghubungkannya dengan jumlah produksi guna memperoleh informasi efisiensi energi melalui parameter Energy Intensity.

## 2. Fitur Utama
- Monitoring tegangan, arus, dan daya.
- Pencatatan konsumsi energi listrik.
- Pemantauan jumlah produksi.
- Perhitungan Energy Intensity.
- Indikator kondisi operasional mesin.
- Estimasi biaya konsumsi listrik.
- Visualisasi data melalui web dashboard.

## 3. Teknologi yang Digunakan
- ESP32 sebagai mikrokontroler.
- Wokwi sebagai simulator perangkat keras.
- MQTT sebagai protokol komunikasi.
- EMQX Cloud sebagai MQTT Broker.
- HTML, CSS, dan JavaScript untuk web dashboard.
- Chart.js untuk visualisasi data.

## 4. Struktur Repository
- `eco_retrofit.ino` — program firmware ESP32.
- `index.html` — kode web dashboard.

## 5. Cara Menjalankan
1. Buka firmware menggunakan Arduino IDE atau lingkungan pengembangan yang mendukung ESP32.
2. Sesuaikan konfigurasi Wi-Fi dan MQTT secara lokal.
3. Jalankan firmware pada ESP32 atau simulator Wokwi.
4. Buka web dashboard melalui web server lokal.
5. Hubungkan dashboard ke MQTT Broker menggunakan konfigurasi yang sesuai.

## 6. Status Pengembangan
Proyek ini dikembangkan sebagai prototipe pemantauan energi berbasis simulasi ESP32 dan Wokwi. Implementasi pada mesin sebenarnya memerlukan sensor pengukuran kelistrikan dan perangkat pendukung yang sesuai.

## 7. Repository
Kode firmware dan web dashboard tersedia dalam repository ini.
