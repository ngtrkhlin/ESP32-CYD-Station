# ESP32 Sensor Data Logging Project

A comprehensive IoT sensor monitoring system that collects environmental data (temperature, humidity, pressure, and PM values) from an ESP32 device and displays it through a web-based dashboard with data visualization, statistics, and mapping capabilities.

## 📋 Table of Contents

- [Features](#features)
- [Prerequisites](#prerequisites)
- [Installation](#installation)
  - [1. Clone from GitHub](#1-clone-from-github)
  - [2. Install Visual Studio Code](#2-install-visual-studio-code)
  - [3. Install PlatformIO Extension](#3-install-platformio-extension)
  - [4. Database Setup](#4-database-setup)
  - [5. Web Server Configuration](#5-web-server-configuration)
  - [6. ESP32 Code Configuration](#6-esp32-code-configuration)
- [Running the Project](#running-the-project)
- [Project Structure](#project-structure)
- [Usage](#usage)
- [Troubleshooting](#troubleshooting)

## ✨ Features

- **Real-time Sensor Data Collection**: ESP32 collects temperature, humidity, pressure, and PM (particulate matter) values
- **Web Dashboard**: View sensor data in a modern, responsive web interface
- **Data Visualization**: Interactive statistics and charts
- **Geographic Mapping**: View sensor locations on an interactive map
- **Data Export**: Export data in CSV, JSON, or XML formats
- **Pagination**: Efficiently browse through large datasets
- **User Authentication**: Secure login and registration system
- **Touch Screen Interface**: LVGL-based GUI on ESP32 device

## 🔧 Prerequisites

Before you begin, ensure you have the following installed:

- **Git** - [Download Git](https://git-scm.com/downloads)
- **Visual Studio Code** - [Download VS Code](https://code.visualstudio.com/)
- **XAMPP** (or similar PHP/MySQL server) - [Download XAMPP](https://www.apachefriends.org/)
- **PHP 7.4+** (included with XAMPP)
- **MySQL/MariaDB** (included with XAMPP)
- **ESP32 Development Board** (e.g., ESP32-DevKitC or compatible)
- **USB Cable** for ESP32 programming

## 📦 Installation

### 1. Clone from GitHub

1. Open **Command Prompt** (Windows) or **Terminal** (Mac/Linux)
2. Navigate to your web server directory (e.g., `C:\xampp\htdocs` for XAMPP on Windows)
3. Clone the repository:
   ```bash
   git clone https://github.com/yourusername/sensor_project.git
   ```
   Or if you have the repository URL:
   ```bash
   git clone <your-repository-url>
   ```
4. Navigate into the project directory:
   ```bash
   cd sensor_project
   ```

### 2. Install Visual Studio Code

1. Download Visual Studio Code from [https://code.visualstudio.com/](https://code.visualstudio.com/)
2. Run the installer and follow the setup wizard
3. Make sure to check "Add to PATH" during installation
4. Launch Visual Studio Code

### 3. Install PlatformIO Extension

PlatformIO is an open-source ecosystem for embedded development. Here's how to install it:

#### Method 1: Through VS Code Extensions Marketplace (Recommended)

1. Open Visual Studio Code
2. Click on the **Extensions** icon in the left sidebar (or press `Ctrl+Shift+X`)
3. In the search box, type: `PlatformIO IDE`
4. Find **PlatformIO IDE** by PlatformIO (it should be the first result)
5. Click the **Install** button
6. Wait for the installation to complete (this may take a few minutes)
7. You may need to restart VS Code after installation

#### Method 2: Through Command Palette

1. Open Visual Studio Code
2. Press `Ctrl+Shift+P` (or `Cmd+Shift+P` on Mac) to open the Command Palette
3. Type: `Extensions: Install Extensions`
4. Search for `PlatformIO IDE`
5. Click Install

#### Verify PlatformIO Installation

1. After installation, you should see a **PlatformIO** icon (alien head) in the left sidebar
2. Click on it to open the PlatformIO Home page
3. If you see the PlatformIO interface, installation was successful!

**Note**: PlatformIO will automatically install necessary tools (Python, compiler toolchains, etc.) on first use. This may take several minutes.

### 4. Database Setup

1. **Start XAMPP Services**:
   - Open XAMPP Control Panel
   - Start **Apache** and **MySQL** services

2. **Create Database**:
   - Open phpMyAdmin: [http://localhost/phpmyadmin](http://localhost/phpmyadmin)
   - Click on "New" to create a new database
   - Name it: `esp_data`
   - Click "Create"

3. **Create Tables**:

   **SensorData Table**:
   ```sql
   CREATE TABLE SensorData (
       id INT(6) UNSIGNED AUTO_INCREMENT PRIMARY KEY,
       sensor VARCHAR(30) NOT NULL,
       location VARCHAR(30) NOT NULL,
       value1 FLOAT,
       value2 FLOAT,
       value3 FLOAT,
       lat VARCHAR(20),
       lng VARCHAR(20),
       pm1_0 FLOAT,
       pm2_5 FLOAT,
       pm4_0 FLOAT,
       pm10_0 FLOAT,
       reading_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
   );
   ```

   **Users Table** (for authentication):
   ```sql
   CREATE TABLE users (
       id INT(6) UNSIGNED AUTO_INCREMENT PRIMARY KEY,
       username VARCHAR(50) NOT NULL UNIQUE,
       password_hash VARCHAR(255) NOT NULL,
       created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
   );
   ```

4. **Update Database Credentials** (if needed):
   - Edit `esp-data.php`, `post-esp-data.php`, `login.php`, `register.php`, and other PHP files
   - Update these lines if your MySQL credentials differ:
     ```php
     $servername = "localhost";
     $username = "root";
     $password = "";  // Your MySQL password (empty for default XAMPP)
     $dbname = "esp_data";
     ```

### 5. Web Server Configuration

1. **Place Project in Web Directory**:
   - If using XAMPP on Windows: `C:\xampp\htdocs\sensor_project`
   - If using XAMPP on Mac: `/Applications/XAMPP/htdocs/sensor_project`
   - If using XAMPP on Linux: `/opt/lampp/htdocs/sensor_project`

2. **Access the Web Application**:
   - Open your browser and navigate to: `http://localhost/sensor_project/register.php`
   - Create a new user account
   - Then login at: `http://localhost/sensor_project/login.php`

3. **Find Your Server IP Address** (needed for ESP32):
   - On Windows: Open Command Prompt and type `ipconfig`
   - Look for "IPv4 Address" (e.g., `192.168.0.38`)
   - On Mac/Linux: Open Terminal and type `ifconfig` or `ip addr`

### 6. ESP32 Code Configuration

1. **Open Project in VS Code**:
   - Open Visual Studio Code
   - Click **File** → **Open Folder**
   - Navigate to and select the `Arduino_code` folder within your project

2. **Configure WiFi and Server Settings**:
   - Open `Arduino_code/src/main.cpp`
   - Update these lines with your values:
     ```cpp
     const char* ssid = "YOUR_WIFI_SSID";
     const char* password = "YOUR_WIFI_PASSWORD";
     const char* serverName = "http://YOUR_SERVER_IP/sensor_project/post-esp-data.php";
     String apiKeyValue = "tPmAT5Ab3j7F9";  // Keep this or change in post-esp-data.php too
     String sensorLocation = "Your Location Name";
     ```

3. **Connect ESP32**:
   - Connect your ESP32 board to your computer via USB cable
   - PlatformIO will automatically detect the board

4. **Upload Code**:
   - Click on the **PlatformIO** icon in the left sidebar
   - Click **PROJECT TASKS** → **esp32dev** → **Upload**
   - Or use the shortcut: Click the checkmark icon (✓) at the bottom toolbar, then click the arrow (→) to upload
   - Wait for the upload to complete

5. **Monitor Serial Output** (optional):
   - Click the plug icon (🔌) in the bottom toolbar to open Serial Monitor
   - Set baud rate to 115200
   - You should see connection status and sensor readings

## 🚀 Running the Project

### Web Application

1. Ensure XAMPP Apache and MySQL are running
2. Open browser: `http://localhost/sensor_project/login.php`
3. Login with your credentials
4. Navigate through:
   - **Data Log**: View all sensor readings with pagination
   - **View Stats**: See statistics and averages
   - **View Map**: Interactive map showing sensor locations
   - **Export**: Download data in various formats

### ESP32 Device

1. Power on your ESP32 device
2. The device will automatically:
   - Connect to WiFi
   - Read sensor values
   - Send data to the web server every few seconds
   - Display data on the touch screen (if equipped)

## 📁 Project Structure

```
sensor_project/
│
├── Arduino_code/              # ESP32 firmware code
│   ├── platformio.ini         # PlatformIO configuration
│   ├── run.bat                # Quick build/upload script
│   └── src/
│       └── main.cpp           # Main ESP32 code
│
├── assets/                    # Web assets
│   ├── css/
│   ├── images/
│   ├── js/
│   └── style.css             # Main stylesheet
│
├── esp-data.php              # Main data log page (with pagination)
├── post-esp-data.php         # API endpoint for ESP32 data
├── login.php                 # User login page
├── register.php              # User registration page
├── logout.php                # Logout handler
├── stats.php                 # Statistics page
├── map.php                   # Map visualization page
├── export.php                # Data export functionality
└── README.md                 # This file
```

## 💻 Usage

### Viewing Sensor Data

1. Login to the web dashboard
2. Click on **Data Log** to see all sensor readings
3. Use pagination controls at the bottom to navigate through pages
4. Each page shows 50 records by default

### Exporting Data

1. On the Data Log page, click one of the export buttons:
   - **CSV / Excel**: For spreadsheet applications
   - **JSON**: For programmatic access
   - **XML**: For structured data exchange

### Viewing Statistics

1. Click **View Stats** in the navigation menu
2. See average values, maximums, minimums, and record counts

### Viewing Map

1. Click **View Map** in the navigation menu
2. See sensor locations plotted on an interactive map
3. Click markers to see sensor details

## 🔍 Troubleshooting

### PlatformIO Issues

**Problem**: PlatformIO extension not installing
- **Solution**: Ensure you have a stable internet connection. Try restarting VS Code and installing again.

**Problem**: "PlatformIO Core not found"
- **Solution**: PlatformIO will auto-install on first use. Wait for the installation to complete (check bottom status bar).

**Problem**: ESP32 not detected
- **Solution**: 
  - Install USB drivers for your ESP32 board (CP2102 or CH340 drivers)
  - Try a different USB cable/port
  - Check Device Manager (Windows) for COM port

### Database Connection Issues

**Problem**: "Connection failed" error
- **Solution**: 
  - Ensure MySQL service is running in XAMPP
  - Verify database credentials in PHP files
  - Check that database `esp_data` exists

### WiFi Connection Issues (ESP32)

**Problem**: ESP32 not connecting to WiFi
- **Solution**:
  - Verify SSID and password in `main.cpp`
  - Ensure WiFi is 2.4GHz (ESP32 doesn't support 5GHz)
  - Check signal strength

**Problem**: Data not appearing in web dashboard
- **Solution**:
  - Verify server IP address in `main.cpp` matches your computer's IP
  - Check that `post-esp-data.php` is accessible: `http://YOUR_IP/sensor_project/post-esp-data.php`
  - Ensure API key matches in both ESP32 code and `post-esp-data.php`
  - Check Serial Monitor for error messages

### Web Server Issues

**Problem**: PHP pages not loading
- **Solution**:
  - Ensure Apache is running in XAMPP
  - Check that files are in correct directory (`htdocs/sensor_project`)
  - Verify PHP is enabled in Apache

**Problem**: Session/login issues
- **Solution**:
  - Clear browser cookies
  - Ensure `session_start()` is called before any output
  - Check PHP error logs in XAMPP

## 📝 Notes

- The default API key is `tPmAT5Ab3j7F9`. Change this in both `main.cpp` and `post-esp-data.php` for security.
- Pagination shows 50 records per page by default. You can modify this in `esp-data.php` by changing `$records_per_page`.
- The ESP32 code is configured for a CYD (Cheap Yellow Display) board. Adjust pin definitions for other boards.

## 📄 License

[Specify your license here]

## 👥 Contributors

[Add contributors here]

## 🙏 Acknowledgments

- PlatformIO for the excellent embedded development platform
- LVGL for the graphics library
- Adafruit for sensor libraries

---

**Happy Coding! 🚀**

