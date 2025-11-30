<?php
$servername = "localhost";
$username = "root";
$password = "";
$dbname = "esp_data";

// 1. Check which format the user wants
if(isset($_GET['format'])) {
    $format = $_GET['format'];
} else {
    die("No format specified");
}

// 2. Connect to Database
$conn = new mysqli($servername, $username, $password, $dbname);
if ($conn->connect_error) { die("Connection failed: " . $conn->connect_error); }

// 3. Get all data (Including PM columns)
$sql = "SELECT id, sensor, location, value1, value2, value3, lat, lng, pm1_0, pm2_5, pm4_0, pm10_0, reading_time FROM SensorData ORDER BY id DESC";
$result = $conn->query($sql);

$data = array();
while($row = $result->fetch_assoc()) {
    $data[] = $row;
}

// 4. Generate the File based on format

// --- JSON FORMAT ---
if($format == 'json') {
    header('Content-Type: application/json');
    header('Content-Disposition: attachment; filename="sensor_data.json"');
    echo json_encode($data, JSON_PRETTY_PRINT);
}

// --- CSV / TXT FORMAT ---
elseif($format == 'csv') {
    header('Content-Type: text/csv');
    header('Content-Disposition: attachment; filename="sensor_data.csv"');
    
    $output = fopen('php://output', 'w');
    
    // Add Header Row (Added PM Headers)
    fputcsv($output, array('ID', 'Sensor', 'Location', 'Temperature', 'Humidity', 'Pressure', 'Lat', 'Lng', 'PM 1.0', 'PM 2.5', 'PM 4.0', 'PM 10', 'Timestamp'));
    
    // Add Data Rows
    foreach ($data as $row) {
        // We explicitly map the array to ensure order, though direct $row works if SQL select order matches
        fputcsv($output, array(
            $row['id'], $row['sensor'], $row['location'], 
            $row['value1'], $row['value2'], $row['value3'], 
            $row['lat'], $row['lng'],
            $row['pm1_0'], $row['pm2_5'], $row['pm4_0'], $row['pm10_0'],
            $row['reading_time']
        ));
    }
    fclose($output);
}

// --- XML FORMAT ---
elseif($format == 'xml') {
    header('Content-Type: text/xml');
    header('Content-Disposition: attachment; filename="sensor_data.xml"');
    
    $xml = new SimpleXMLElement('<root/>');
    
    foreach ($data as $row) {
        $track = $xml->addChild('record');
        $track->addChild('id', $row['id']);
        $track->addChild('sensor', $row['sensor']);
        $track->addChild('location', $row['location']);
        $track->addChild('temperature', $row['value1']);
        $track->addChild('humidity', $row['value2']);
        $track->addChild('pressure', $row['value3']);
        $track->addChild('pm1_0', $row['pm1_0']);
        $track->addChild('pm2_5', $row['pm2_5']);
        $track->addChild('pm4_0', $row['pm4_0']);
        $track->addChild('pm10_0', $row['pm10_0']);
        $track->addChild('latitude', $row['lat']);
        $track->addChild('longitude', $row['lng']);
        $track->addChild('time', $row['reading_time']);
    }
    
    echo $xml->asXML();
}

$conn->close();
exit();
?>