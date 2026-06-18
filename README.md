# 💡 IoT LED Controller & Monitoring System

Sistem IoT berbasis **ESP32** untuk mengontrol LED dan mendeteksi gerakan menggunakan sensor PIR. Dilengkapi dengan integrasi **Blynk Cloud IoT**, layar **LCD 1602 I2C** dengan sinkronisasi waktu **NTP**, serta pengiriman log data secara real-time ke web server lokal (PHP/MySQL) via **HTTP POST API**.

---

## 🛠️ Folder Structure

```text
led-controller/
├── firmware/
│   └── led_controller_v2.ino    # Source code untuk ESP32 (Arduino IDE)
├── web/
│   ├── index.php                # Panel monitoring web (frontend & log viewer)
│   └── api/
│       └── data.php             # REST API endpoint untuk menerima data dari ESP32
├── .gitignore
└── README.md
```

---

## 🔌 Hardware Wiring & Pinout

Berikut adalah konfigurasi PIN pada **ESP32 DevKit C V4**:

| Komponen | Pin ESP32 | Keterangan |
| :--- | :--- | :--- |
| **PIR Motion Sensor** | `GPIO 13` | Sensor deteksi gerakan |
| **LED Merah** | `GPIO 0` | Indikator Gerakan Terdeteksi / Status Aktif |
| **LED Kuning / Hijau** | `GPIO 4` | Indikator Kondisi Aman |
| **LED Biru** | `GPIO 2` | Indikator Mode Otomatis (AUTO) Aktif |
| **LCD 1602 I2C (SDA)** | `GPIO 21` | Data I2C |
| **LCD 1602 I2C (SCL)** | `GPIO 22` | Clock I2C |

---

## 🚀 Fitur Utama

1. **Dual Mode (AUTO & MANUAL)**:
   - **Mode AUTO (Default)**: Sistem menggunakan sensor PIR untuk mendeteksi gerakan. Jika terdeteksi gerakan, LED Merah menyala, LCD menampilkan scrolling text *"GERAKAN TERDETEKSI !"*, dan status dikirim ke Blynk. Jika tidak ada gerakan, sistem melakukan countdown selama 10 detik lalu kembali ke kondisi aman (LED Kuning menyala).
   - **Mode MANUAL**: Pengguna dapat mengontrol LED secara manual lewat aplikasi Blynk atau Serial Monitor.
2. **Blynk IoT Integration**:
   - Kontrol switch mode AUTO/MANUAL (Virtual Pin `V0`).
   - Kontrol LED Merah secara manual (Virtual Pin `V1`).
   - Indikator deteksi PIR secara visual di widget Blynk (Virtual Pin `V2`).
   - Tampilan status sistem real-time di widget Labeled Value (Virtual Pin `V3`).
3. **NTP Time Synchronization**:
   - Sinkronisasi jam secara otomatis lewat internet menggunakan NTP Server (`pool.ntp.org`) disesuaikan ke Zona Waktu Indonesia Barat (WIB, UTC+7).
4. **Local Database Logger**:
   - ESP32 mengirim data sensor dan status LED ke server lokal setiap 5 detik melalui HTTP POST JSON payload.
   - Panel monitoring web menampilkan 15 log data terbaru dan melakukan *auto-refresh* setiap 5 detik.

---

## 💻 Langkah Instalasi & Penggunaan

### 1. Database Setup
Buat database MySQL baru (misal menggunakan phpMyAdmin dari Laragon/XAMPP) dengan nama **`iot_led`**, kemudian jalankan query SQL berikut untuk membuat tabel:

```sql
CREATE DATABASE IF NOT EXISTS iot_led;
USE iot_led;

CREATE TABLE IF NOT EXISTS data_log (
    id INT AUTO_INCREMENT PRIMARY KEY,
    mode VARCHAR(10) NOT NULL,
    pir INT NOT NULL,
    led_blue INT NOT NULL,
    led_yellow INT NOT NULL,
    led_red INT NOT NULL,
    jam VARCHAR(10) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
```

### 2. Konfigurasi Web Panel
Sesuaikan kredensial koneksi database MySQL di file [web/index.php](file:///c:/laragon/www/led-controller/web/index.php) dan [web/api/data.php](file:///c:/laragon/www/led-controller/web/api/data.php):
```php
$host = 'localhost';
$user = 'root';
$pass = '';
$db   = 'iot_led';
```

### 3. Konfigurasi ESP32 (Arduino IDE)
Buka file [firmware/led_controller_v2.ino](file:///c:/laragon/www/led-controller/firmware/led_controller_v2.ino) dan sesuaikan:
- **Blynk Template Credentials** (pada baris 68-70) sesuai akun Blynk Anda.
- **WiFi SSID & Password** (pada baris 95-96).
- **Server URL API** (pada baris 108) menggunakan alamat IP komputer lokal Anda (contoh: `http://192.168.1.5:8080/led-controller/web/api/data.php`).

---

## 🖥️ Perintah Serial Monitor
Anda juga dapat berinteraksi dengan ESP32 melalui Serial Monitor (Baud Rate: **115200**):
- `AUTO` : Beralih ke Mode Otomatis.
- `MANUAL` : Beralih ke Mode Manual.
- `RED ON` : Menyalakan LED Merah (Hanya di mode MANUAL).
- `RED OFF` : Mematikan LED Merah / Menyalakan LED Kuning (Hanya di mode MANUAL).
- `ALL OFF` : Mematikan semua LED (Hanya di mode MANUAL).
- `STATUS` : Menampilkan status koneksi, sensor, dan LED saat ini.
- `HELP` : Menampilkan daftar perintah serial.
