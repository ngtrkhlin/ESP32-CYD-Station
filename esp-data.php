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
    <title>Sensor Data Log</title>
    <link rel="stylesheet" href="assets/style.css">
</head>
<body>

<div class="container">
    <div class="header">
        <h1>Sensor Data Log</h1>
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
        <div class="download-section">
            <strong>Download Data:</strong>
            <a href="export.php?format=csv" class="btn btn-success">CSV / Excel</a>
            <a href="export.php?format=json" class="btn btn-success">JSON</a>
            <a href="export.php?format=xml" class="btn btn-success">XML</a>
        </div>

<?php
$servername = "localhost";
$username = "root";
$password = "";
$dbname = "esp_data";

$conn = new mysqli($servername, $username, $password, $dbname);
if ($conn->connect_error) { die("Connection failed: " . $conn->connect_error); } 

// Pagination configuration
$records_per_page = 50;
$current_page = isset($_GET['page']) ? (int)$_GET['page'] : 1;
if ($current_page < 1) $current_page = 1;
$offset = ($current_page - 1) * $records_per_page;

// Get total number of records
$count_sql = "SELECT COUNT(*) as total FROM SensorData";
$count_result = $conn->query($count_sql);
$total_records = $count_result->fetch_assoc()['total'];
$total_pages = ceil($total_records / $records_per_page);

// Ensure current page doesn't exceed total pages
if ($current_page > $total_pages && $total_pages > 0) {
    $current_page = $total_pages;
    $offset = ($current_page - 1) * $records_per_page;
}

// Main query with pagination
$sql = "SELECT id, sensor, location, value1, value2, value3, lat, lng, pm1_0, pm2_5, pm4_0, pm10_0, reading_time 
        FROM SensorData 
        ORDER BY id DESC 
        LIMIT $records_per_page OFFSET $offset";

echo '<div class="pagination-info">
        <p>Showing ' . (($current_page - 1) * $records_per_page + 1) . ' to ' . min($current_page * $records_per_page, $total_records) . ' of ' . $total_records . ' records</p>
      </div>';

echo '<div class="table-container">
      <table>
      <thead>
      <tr> 
        <th>ID</th> 
        <th>Sensor</th> 
        <th>Location</th> 
        <th>Temperature</th> 
        <th>Humidity</th>
        <th>Pressure</th> 
        <th>PM 1.0</th>
        <th>PM 2.5</th>
        <th>PM 4.0</th>
        <th>PM 10</th>
        <th>Latitude</th>
        <th>Longitude</th>
        <th>Timestamp</th> 
      </tr>
      </thead>
      <tbody>';
 
if ($result = $conn->query($sql)) {
    if ($result->num_rows > 0) {
        while ($row = $result->fetch_assoc()) {
            echo '<tr> 
                    <td>' . htmlspecialchars($row["id"]) . '</td> 
                    <td>' . htmlspecialchars($row["sensor"]) . '</td> 
                    <td>' . htmlspecialchars($row["location"]) . '</td> 
                    <td>' . htmlspecialchars($row["value1"]) . '</td> 
                    <td>' . htmlspecialchars($row["value2"]) . '</td>
                    <td>' . htmlspecialchars($row["value3"]) . '</td> 
                    <td>' . htmlspecialchars($row["pm1_0"]) . '</td>
                    <td>' . htmlspecialchars($row["pm2_5"]) . '</td>
                    <td>' . htmlspecialchars($row["pm4_0"]) . '</td>
                    <td>' . htmlspecialchars($row["pm10_0"]) . '</td>
                    <td>' . htmlspecialchars($row["lat"]) . '</td>
                    <td>' . htmlspecialchars($row["lng"]) . '</td>
                    <td>' . htmlspecialchars($row["reading_time"]) . '</td> 
                  </tr>';
        }
    } else {
        echo '<tr><td colspan="13" style="text-align: center; padding: 20px;">No records found.</td></tr>';
    }
    $result->free();
}

$conn->close();
?>

      </tbody>
      </table>
      </div>

<?php
// Pagination controls
if ($total_pages > 1) {
    echo '<div class="pagination">';
    
    // Previous button
    if ($current_page > 1) {
        echo '<a href="?page=' . ($current_page - 1) . '" class="btn btn-secondary">Previous</a>';
    } else {
        echo '<span class="btn btn-secondary" style="opacity: 0.5; cursor: not-allowed;">Previous</span>';
    }
    
    // Page numbers
    $start_page = max(1, $current_page - 2);
    $end_page = min($total_pages, $current_page + 2);
    
    if ($start_page > 1) {
        echo '<a href="?page=1" class="btn">1</a>';
        if ($start_page > 2) {
            echo '<span class="pagination-ellipsis">...</span>';
        }
    }
    
    for ($i = $start_page; $i <= $end_page; $i++) {
        if ($i == $current_page) {
            echo '<span class="btn btn-active">' . $i . '</span>';
        } else {
            echo '<a href="?page=' . $i . '" class="btn">' . $i . '</a>';
        }
    }
    
    if ($end_page < $total_pages) {
        if ($end_page < $total_pages - 1) {
            echo '<span class="pagination-ellipsis">...</span>';
        }
        echo '<a href="?page=' . $total_pages . '" class="btn">' . $total_pages . '</a>';
    }
    
    // Next button
    if ($current_page < $total_pages) {
        echo '<a href="?page=' . ($current_page + 1) . '" class="btn btn-secondary">Next</a>';
    } else {
        echo '<span class="btn btn-secondary" style="opacity: 0.5; cursor: not-allowed;">Next</span>';
    }
    
    echo '</div>';
}
?> 
      </tbody>
      </table>
      </div>
    </div>
</div>
</body></html>