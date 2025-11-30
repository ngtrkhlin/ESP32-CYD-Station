<?php
session_start();
// Check if user is logged in
if (!isset($_SESSION['user_id'])) {
    header("Location: login.php"); // Send them to login page
    exit();
}
?>
<!DOCTYPE html>
<html>
<head>
    <title>Rover Map - Sensor Project</title>
    <link rel="stylesheet" href="assets/style.css">
    <!-- Essential Leaflet.js for OpenStreetMap -->
    <link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css" />
    <script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script>
</head>
<body>

<div class="container">
    <div class="header">
        <h1>Rover GPS Locations</h1>
        <div class="user-info">
            <div class="welcome">Welcome, <strong><?php echo htmlspecialchars($_SESSION['username']); ?></strong></div>
        </div>
    </div>

    <div class="nav">
        <a href="esp-data.php">Data Log</a>
        <a href="stats.php">View Stats</a>
        <a href="map.php">View Map</a>
        <a href="logout.php" class="logout-btn">Logout</a>
    </div>

    <div class="content">
        <!-- Map Container (Must have defined height) -->
        <div id="map" class="map-container" style="height: 600px; width: 100%;"></div>

<?php
$servername = "localhost";
$username = "root";
$password = "";
$dbname = "esp_data";

// 1. Get Data from Database
$conn = new mysqli($servername, $username, $password, $dbname);
if ($conn->connect_error) { die("Connection failed: " . $conn->connect_error); }

// Only select rows that actually have GPS data
$sql = "SELECT id, value1, reading_time, lat, lng FROM SensorData WHERE lat != '' AND lng != '' ORDER BY id DESC LIMIT 50";
$result = $conn->query($sql);

$mapPoints = array();

if ($result->num_rows > 0) {
    while ($row = $result->fetch_assoc()) {
        $mapPoints[] = $row;
    }
}
$conn->close();
?>

<!-- 2. Javascript to render markers -->
<script>
    // Create Map
    var map = L.map('map').setView([52.2297, 21.0122], 13); // Default view Warsaw

    // Add Tiles
    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
        attribution: '© OpenStreetMap contributors'
    }).addTo(map);

    // Load Database Points
    var locations = <?php echo json_encode($mapPoints); ?>;

    // Add Markers
    for (var i = 0; i < locations.length; i++) {
        var point = locations[i];
        var lat = parseFloat(point.lat);
        var lng = parseFloat(point.lng);

        if (!isNaN(lat) && !isNaN(lng)) {
            var marker = L.marker([lat, lng]).addTo(map);
            marker.bindPopup("<b>ID:</b> " + point.id + "<br>Time: " + point.reading_time);
        }
    }
</script>

    </div>
</div>

</body>
</html>