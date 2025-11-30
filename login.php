<?php
session_start();
$servername = "localhost";
$username = "root";
$password = "";
$dbname = "esp_data";

if ($_SERVER["REQUEST_METHOD"] == "POST") {
    $conn = new mysqli($servername, $username, $password, $dbname);
    
    $user = $_POST['username'];
    $pass = $_POST['password'];

    $sql = "SELECT id, username, password_hash FROM users WHERE username='$user'";
    $result = $conn->query($sql);

    if ($result->num_rows > 0) {
        $row = $result->fetch_assoc();
        // Verify the encrypted password
        if (password_verify($pass, $row['password_hash'])) {
            // Success! Save user info in session
            $_SESSION['user_id'] = $row['id'];
            $_SESSION['username'] = $row['username'];
            header("Location: esp-data.php"); // Redirect to dashboard
            exit();
        } else {
            echo "Invalid password.";
        }
    } else {
        echo "User not found.";
    }
    $conn->close();
}
?>

<!DOCTYPE html>
<html>
<body>
    <h2>Login</h2>
    <form method="post" action="">
        Username: <input type="text" name="username" required><br><br>
        Password: <input type="password" name="password" required><br><br>
        <input type="submit" value="Login">
    </form>
    <p>No account? <a href="register.php">Register here</a></p>
</body>
</html>