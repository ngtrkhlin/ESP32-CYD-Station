<?php
session_start();
if (!isset($_SESSION['user_id'])) { header("Location: login.php"); exit(); }

$servername = "localhost";
$username = "root";
$password = "";
$dbname = "esp_data";

$conn = new mysqli($servername, $username, $password, $dbname);
if ($conn->connect_error) { die("Connection failed: " . $conn->connect_error); }

// Get all GPS points ordered by time
$sql = "SELECT lat, lng, reading_time FROM SensorData WHERE lat != '' AND lng != '' ORDER BY id ASC";
$result = $conn->query($sql);

$totalDistance = 0;
$totalPoints = 0;
$startTime = "";
$endTime = "";

$previousLat = 0;
$previousLng = 0;

// Haversine Formula Function (Calculates distance between two coordinates in km)
function getDistance($lat1, $lon1, $lat2, $lon2) {
    $earthRadius = 6371; // km

    $dLat = deg2rad($lat2 - $lat1);
    $dLon = deg2rad($lon2 - $lon1);

    $a = sin($dLat/2) * sin($dLat/2) +
         cos(deg2rad($lat1)) * cos(deg2rad($lat2)) *
         sin($dLon/2) * sin($dLon/2);

    $c = 2 * atan2(sqrt($a), sqrt(1-$a));
    return $earthRadius * $c;
}

if ($result->num_rows > 0) {
    while ($row = $result->fetch_assoc()) {
        $currentLat = floatval($row["lat"]);
        $currentLng = floatval($row["lng"]);

        // Save start time of the first record
        if ($totalPoints == 0) {
            $startTime = $row["reading_time"];
        }
        $endTime = $row["reading_time"];

        // If this is not the first point, calculate distance from the previous point
        if ($totalPoints > 0) {
            $dist = getDistance($previousLat, $previousLng, $currentLat, $currentLng);
            $totalDistance += $dist;
        }

        // Set current as previous for next loop
        $previousLat = $currentLat;
        $previousLng = $currentLng;
        $totalPoints++;
    }
}
$conn->close();
?>

<!DOCTYPE html>
<html>
<body>

    <h1>Ride Statistics</h1>
    <a href="esp-data.php">Back to Log</a> | <a href="map.php">View Map</a>
    <br><br>

    <hr>
    
    <h3>Total Data Points</h3>
    <p><?php echo $totalPoints; ?></p>

    <h3>Total Distance Travelled</h3>
    <p><?php echo number_format($totalDistance, 4); ?> km</p>
    <p><i>(Note: Distance will be 0 if the GPS coordinates do not change)</i></p>

    <h3>Total Duration</h3>
    <p>
        <?php 
            if($startTime && $endTime) {
                $start = new DateTime($startTime);
                $end = new DateTime($endTime);
                $diff = $start->diff($end);
                echo $diff->format('%H hours %I minutes %S seconds');
            } else {
                echo "0";
            }
        ?>
    </p>

    <hr>

</body>
</html>