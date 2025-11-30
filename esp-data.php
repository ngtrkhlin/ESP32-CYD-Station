<?php
session_start();
// Check if user is logged in
if (!isset($_SESSION['user_id'])) {
    header("Location: login.php"); // Send them to login page
    exit();
}
?>
<!DOCTYPE html>
<html><body>

<h1>Sensor Data Log</h1>
<p>
    <a href="stats.php">View Stats</a> |
    <a href="logout.php">Logout</a> |
    <a href="map.php">View Map</a> | 
    <strong>Download Data: </strong>
    <a href="export.php?format=csv"><button>CSV / Excel</button></a>
    <a href="export.php?format=json"><button>JSON</button></a>
    <a href="export.php?format=xml"><button>XML</button></a>
</p>
<br>

<?php
$servername = "localhost";
$username = "root";
$password = "";
$dbname = "esp_data";

$conn = new mysqli($servername, $username, $password, $dbname);
if ($conn->connect_error) { die("Connection failed: " . $conn->connect_error); } 

// NEW: Added pm columns to SELECT
$sql = "SELECT id, sensor, location, value1, value2, value3, lat, lng, pm1_0, pm2_5, pm4_0, pm10_0, reading_time FROM SensorData ORDER BY id DESC";

echo '<table border="1" cellspacing="0" cellpadding="5">
      <tr> 
        <td>ID</td> 
        <td>Sensor</td> 
        <td>Location</td> 
        <td>Temperature</td> 
        <td>Humidity</td>
        <td>Pressure</td> 
        <td>PM 1.0</td>
        <td>PM 2.5</td>
        <td>PM 4.0</td>
        <td>PM 10</td>
        <td>Latitude</td>
        <td>Longitude</td>
        <td>Timestamp</td> 
      </tr>';
 
if ($result = $conn->query($sql)) {
    while ($row = $result->fetch_assoc()) {
        echo '<tr> 
                <td>' . $row["id"] . '</td> 
                <td>' . $row["sensor"] . '</td> 
                <td>' . $row["location"] . '</td> 
                <td>' . $row["value1"] . '</td> 
                <td>' . $row["value2"] . '</td>
                <td>' . $row["value3"] . '</td> 
                <td>' . $row["pm1_0"] . '</td>
                <td>' . $row["pm2_5"] . '</td>
                <td>' . $row["pm4_0"] . '</td>
                <td>' . $row["pm10_0"] . '</td>
                <td>' . $row["lat"] . '</td>
                <td>' . $row["lng"] . '</td>
                <td>' . $row["reading_time"] . '</td> 
              </tr>';
    }
    $result->free();
}

$conn->close();
?> 
</table>
</body></html>