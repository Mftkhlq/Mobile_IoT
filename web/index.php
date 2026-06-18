<?php
// Koneksi database
$host = 'localhost';
$user = 'root';
$pass = '';
$db   = 'iot_led';

$conn = new mysqli($host, $user, $pass, $db);
if ($conn->connect_error) {
    die("Koneksi gagal: " . $conn->connect_error);
}

// Ambil 15 data terbaru (agar tabel tidak terlalu panjang)
$result = $conn->query("SELECT * FROM data_log ORDER BY id DESC LIMIT 15");
?>
<!DOCTYPE html>
<html lang="id">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Monitoring LED Controller</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            margin: 20px;
            background: #f4f4f4;
        }
        h2 {
            color: #333;
        }
        table {
            width: 100%;
            border-collapse: collapse;
            background: white;
            box-shadow: 0 0 5px rgba(0,0,0,0.1);
        }
        th, td {
            padding: 10px;
            border: 1px solid #ddd;
            text-align: center;
        }
        th {
            background: #4CAF50;
            color: white;
        }
        .auto { background: #d4edda; }
        .manual { background: #fff3cd; }
        .refresh-info {
            margin-top: 10px;
            font-size: 0.9em;
            color: #666;
        }
    </style>
    <!-- Auto refresh setiap 5 detik -->
    <meta http-equiv="refresh" content="5">
</head>
<body>
    <h2>📊 Monitoring LED Controller - Data Log</h2>
    <div class="update-info">15 Data terbaru.</div>
    <table>
        <tr>
            <th>ID</th>
            <th>Mode</th>
            <th>PIR</th>
            <th>LED Biru</th>
            <th>LED Kuning</th>
            <th>LED Merah</th>
            <th>Jam</th>
            <th>Waktu</th>
        </tr>
        <?php while($row = $result->fetch_assoc()): ?>
        <tr class="<?= ($row['mode'] == 'AUTO') ? 'auto' : 'manual' ?>">
            <td><?= $row['id'] ?></td>
            <td><?= htmlspecialchars($row['mode']) ?></td>
            <td><?= $row['pir'] ? '✅ Gerak' : '❌ Diam' ?></td>
            <td><?= $row['led_blue']? '🔵 ON' : '⚫ OFF' ?></td>
            <td><?= $row['led_yellow'] ? '🟡 ON' : '⚫ OFF' ?></td>
            <td><?= $row['led_red']  ? '🔴 ON' : '⚫ OFF' ?></td>
            <td><?= htmlspecialchars($row['jam']) ?></td>
            <td><?= $row['created_at'] ?></td>
        </tr>
        <?php endwhile; ?>
    </table>
    <div class="refresh-info">Diupdate otomatis setiap 5 detik.</div>
</body>
</html>