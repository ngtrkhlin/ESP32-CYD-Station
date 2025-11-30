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
            header("Location: login.php?error=1");
            exit();
        }
    } else {
        header("Location: login.php?error=1");
        exit();
    }
    $conn->close();
}
?>

<!DOCTYPE html>
<html>
<head>
    <title>Login - Sensor Project</title>
    <link rel="stylesheet" href="assets/style.css">
</head>
<body>
    <div class="container">
        <div class="content">
            <div class="form-container">
                <h2 class="page-title text-center">Login</h2>
                <?php if (isset($_GET['registered'])): ?>
                    <div class="alert alert-success">Registration successful! Please login.</div>
                <?php endif; ?>
                <?php if (isset($_GET['error'])): ?>
                    <div class="alert alert-error">Invalid username or password.</div>
                <?php endif; ?>
                <form method="post" action="">
                    <div class="form-group">
                        <label for="username">Username</label>
                        <input type="text" id="username" name="username" required>
                    </div>
                    <div class="form-group">
                        <label for="password">Password</label>
                        <input type="password" id="password" name="password" required>
                    </div>
                    <div class="form-group">
                        <input type="submit" value="Login">
                    </div>
                </form>
                <p class="text-center mt-20">No account? <a href="register.php">Register here</a></p>
            </div>
        </div>
    </div>
</body>
</html>