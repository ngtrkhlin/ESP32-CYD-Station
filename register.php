<?php
$servername = "localhost";
$username = "root";
$password = "";
$dbname = "esp_data";

// Handle Form Submission
if ($_SERVER["REQUEST_METHOD"] == "POST") {
    $conn = new mysqli($servername, $username, $password, $dbname);
    
    $user = $_POST['username'];
    $email = $_POST['email'];
    // Securely hash the password
    $pass = password_hash($_POST['password'], PASSWORD_DEFAULT);

    $sql = "INSERT INTO users (username, email, password_hash) VALUES ('$user', '$email', '$pass')";

    if ($conn->query($sql) === TRUE) {
        header("Location: login.php?registered=1");
        exit();
    } else {
        header("Location: register.php?error=1");
        exit();
    }
    $conn->close();
}
?>

<!DOCTYPE html>
<html>
<head>
    <title>Register - Sensor Project</title>
    <link rel="stylesheet" href="assets/style.css">
</head>
<body>
    <div class="container">
        <div class="content">
            <div class="form-container">
                <h2 class="page-title text-center">Register New User</h2>
                <?php if (isset($_GET['error'])): ?>
                    <div class="alert alert-error">Registration failed. Username may already exist.</div>
                <?php endif; ?>
                <form method="post" action="">
                    <div class="form-group">
                        <label for="username">Username</label>
                        <input type="text" id="username" name="username" required>
                    </div>
                    <div class="form-group">
                        <label for="email">Email</label>
                        <input type="email" id="email" name="email">
                    </div>
                    <div class="form-group">
                        <label for="password">Password</label>
                        <input type="password" id="password" name="password" required>
                    </div>
                    <div class="form-group">
                        <input type="submit" value="Register">
                    </div>
                </form>
                <p class="text-center mt-20">Already have an account? <a href="login.php">Login here</a></p>
            </div>
        </div>
    </div>
</body>
</html>