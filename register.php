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
        echo "Registration successful! <a href='login.php'>Login here</a>";
    } else {
        echo "Error: " . $conn->error;
    }
    $conn->close();
}
?>

<!DOCTYPE html>
<html>
<body>
    <h2>Register New User</h2>
    <form method="post" action="">
        Username: <input type="text" name="username" required><br><br>
        Email: <input type="email" name="email"><br><br>
        Password: <input type="password" name="password" required><br><br>
        <input type="submit" value="Register">
    </form>
    <p>Already have an account? <a href="login.php">Login here</a></p>
</body>
</html>