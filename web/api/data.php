<?php
header('Content-Type: application/json');

$host     = 'localhost';
$user     = 'root';
$password = '';          // Laragon default password kosong
$database = 'iot_led';

$json = file_get_contents('php://input');
$data = json_decode($json, true);

if (!$data) {
    http_response_code(400);
    echo json_encode(['status' => 'error', 'message' => 'Invalid JSON']);
    exit;
}

$conn = new mysqli($host, $user, $password, $database);
if ($conn->connect_error) {
    http_response_code(500);
    echo json_encode(['status' => 'error', 'message' => 'DB connection failed']);
    exit;
}

$stmt = $conn->prepare("INSERT INTO data_log (mode, pir, led_red, led_yellow, led_blue, jam) VALUES (?, ?, ?, ?, ?, ?)");
$stmt->bind_param('siiiis',
    $data['mode'],
    $data['pir'],
    $data['led_red'],
    $data['led_yellow'],
    $data['led_blue'],
    $data['jam']
);

if ($stmt->execute()) {
    http_response_code(200);
    echo json_encode(['status' => 'success']);
} else {
    http_response_code(500);
    echo json_encode(['status' => 'error', 'message' => $stmt->error]);
}

$stmt->close();
$conn->close();
?>