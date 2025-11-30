<?php
$servername = "localhost";
$username = "root";
$password = "";
$dbname = "esp_data";

$api_key_value = "tPmAT5Ab3j7F9";

$api_key= $sensor = $location = $value1 = $value2 = $value3 = $lat = $lng = "";
$pm1 = $pm25 = $pm4 = $pm10 = "";

if ($_SERVER["REQUEST_METHOD"] == "POST") {
    $api_key = test_input($_POST["api_key"]);
    if($api_key == $api_key_value) {
        $sensor = test_input($_POST["sensor"]);
        $location = test_input($_POST["location"]);
        $value1 = test_input($_POST["value1"]);
        $value2 = test_input($_POST["value2"]);
        $value3 = test_input($_POST["value3"]);
        $lat = test_input($_POST["lat"]);
        $lng = test_input($_POST["lng"]);

        // --- FIXED SECTION BELOW ---
        // Changed "pm25" to "pm2_5" to match the ESP32 code
        $pm1 = isset($_POST["pm1"]) ? test_input($_POST["pm1"]) : "";
        $pm25 = isset($_POST["pm2_5"]) ? test_input($_POST["pm2_5"]) : ""; 
        $pm4 = isset($_POST["pm4"]) ? test_input($_POST["pm4"]) : "";
        $pm10 = isset($_POST["pm10"]) ? test_input($_POST["pm10"]) : "";
        // ---------------------------
        
        $conn = new mysqli($servername, $username, $password, $dbname);
        if ($conn->connect_error) {
            die("Connection failed: " . $conn->connect_error);
        } 
        
        // Ensure your database column names match these exactly: pm1_0, pm2_5, pm4_0, pm10_0
        $sql = "INSERT INTO SensorData (sensor, location, value1, value2, value3, lat, lng, pm1_0, pm2_5, pm4_0, pm10_0)
        VALUES ('" . $sensor . "', '" . $location . "', '" . $value1 . "', '" . $value2 . "', '" . $value3 . "', '" . $lat . "', '" . $lng . "', '" . $pm1 . "', '" . $pm25 . "', '" . $pm4 . "', '" . $pm10 . "')";
        
        if ($conn->query($sql) === TRUE) {
            echo "New record created successfully";
        } else {
            echo "Error: " . $sql . "<br>" . $conn->error;
        }
        $conn->close();
    }
    else {
        echo "Wrong API Key provided.";
    }
}
else {
    echo "No data posted with HTTP POST.";
}

function test_input($data) {
    $data = trim($data);
    $data = stripslashes($data);
    $data = htmlspecialchars($data);
    return $data;
}
?>