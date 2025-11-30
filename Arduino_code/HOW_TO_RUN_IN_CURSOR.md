# 🎯 How to Run ESP32 Code in Cursor with PlatformIO IDE Extension

## ✅ Step-by-Step Instructions

### Step 1: Install PlatformIO IDE Extension

1. **Open Extensions Panel**:
   - Press `Ctrl+Shift+X` OR
   - Click the Extensions icon in the left sidebar (four squares)

2. **Search and Install**:
   - Type: `PlatformIO IDE`
   - Look for: **"PlatformIO IDE"** by PlatformIO
   - Click **Install**
   - Wait for installation to complete
   - **IMPORTANT**: Restart Cursor when prompted

### Step 2: Open Your Project Folder

1. **File → Open Folder** (or `Ctrl+K Ctrl+O`)
2. Navigate to and select: `C:\xampp\htdocs\sensor_project\Arduino_code`
3. Click **Select Folder**

### Step 3: Wait for PlatformIO to Initialize

After opening the folder:
- PlatformIO will detect `platformio.ini`
- You'll see a notification: "PlatformIO: Initializing..."
- Wait 30-60 seconds for it to finish
- Check bottom-right corner for status

### Step 4: Access PlatformIO Tasks

**Method A: Using the Sidebar (Easiest)**

1. Look for the **PlatformIO icon** in the left sidebar (looks like an alien head or "PIO")
2. Click it to open PlatformIO panel
3. You should see:
   ```
   PROJECT TASKS
   └── esp32dev
       ├── General
       │   ├── Build
       │   ├── Upload
       │   ├── Clean
       │   └── ...
       └── Advanced
   ```

**Method B: Using Command Palette**

1. Press `Ctrl+Shift+P`
2. Type: `PlatformIO:`
3. You'll see options like:
   - `PlatformIO: Build`
   - `PlatformIO: Upload`
   - `PlatformIO: Serial Monitor`

### Step 5: Build Your Project

1. Click **Build** (under `esp32dev` → `General`)
   - OR press `Ctrl+Alt+B`
   - OR use Command Palette: `PlatformIO: Build`

2. **First Build Takes Time**:
   - Downloads ESP32 platform (200+ MB)
   - Downloads all libraries
   - Takes 2-5 minutes
   - Watch the bottom status bar for progress

3. **Wait for Success**:
   - Look for: `✓ SUCCESS` in the terminal/output panel
   - If errors appear, check them carefully

### Step 6: Upload to ESP32

**Before Uploading:**
1. Connect your ESP32 via USB
2. Check COM port in Device Manager
3. Update `platformio.ini` line 12 if needed: `upload_port = COM7`

**Upload:**
1. Click **Upload** (under `esp32dev` → `General`)
   - OR press `Ctrl+Alt+U`
   - OR use Command Palette: `PlatformIO: Upload`

2. **Wait for Success**:
   - You'll see: `*** [upload] Success`
   - ESP32 will restart automatically
   - Your code is now running!

### Step 7: View Serial Output (Optional)

1. Click **Monitor** (under `esp32dev` → `General`)
   - OR press `Ctrl+Alt+S`
   - OR use Command Palette: `PlatformIO: Serial Monitor`

2. You'll see:
   - WiFi connection status
   - Sensor readings
   - HTTP POST confirmations

---

## 🔧 Troubleshooting

### ❌ "PlatformIO icon not showing"

**Solution:**
- Make sure you opened the `Arduino_code` folder (not parent folder)
- Check that `platformio.ini` exists in the folder
- Restart Cursor
- Reinstall PlatformIO IDE extension

### ❌ "No tasks found" or "esp32dev not showing"

**Solution:**
1. Check `platformio.ini` exists and is valid
2. Open Command Palette (`Ctrl+Shift+P`)
3. Run: `PlatformIO: Rebuild IntelliSense Index`
4. Or: `PlatformIO: Initialize or Update PlatformIO Project`

### ❌ "Build failed" or "Library not found"

**Solution:**
1. First build downloads everything - wait for it to finish
2. Check internet connection
3. Try: `PlatformIO: Clean` then rebuild
4. Check `platformio.ini` has correct library names

### ❌ "Upload failed" or "Port not found"

**Solution:**
1. Check ESP32 is connected via USB
2. Find COM port: Device Manager → Ports (COM & LPT)
3. Update `platformio.ini`: `upload_port = COM3` (your port)
4. Close Arduino IDE if open (it locks the port)
5. Try pressing BOOT button on ESP32 during upload

### ❌ "Command 'PlatformIO: ...' not found"

**Solution:**
- Extension not fully installed
- Restart Cursor
- Reinstall PlatformIO IDE extension
- Check Extensions panel shows it's enabled

---

## 📍 Visual Guide - Where to Click

```
Cursor Window Layout:
┌─────────────────────────────────────┐
│ File Edit View ...                 │
├─────────┬───────────────────────────┤
│         │                           │
│  📁     │   Your Code Editor       │
│  🔍     │   (sensorweather.ino)    │
│  🧩 PIO │                           │
│         │                           │
│  ← Click│                           │
│  PIO    │                           │
│  icon   │                           │
│         │                           │
└─────────┴───────────────────────────┘
         │
         └─→ Opens PlatformIO Panel
            └─→ PROJECT TASKS
               └─→ esp32dev
                  └─→ Build / Upload
```

---

## ⚡ Quick Reference

| Action | Where to Find |
|--------|---------------|
| **Build** | PlatformIO sidebar → esp32dev → General → Build |
| **Upload** | PlatformIO sidebar → esp32dev → General → Upload |
| **Monitor** | PlatformIO sidebar → esp32dev → General → Monitor |
| **Keyboard** | `Ctrl+Alt+B` (Build), `Ctrl+Alt+U` (Upload) |
| **Command** | `Ctrl+Shift+P` → Type "PlatformIO:" |

---

## 🎯 Summary

1. ✅ Install PlatformIO IDE extension
2. ✅ Open `Arduino_code` folder
3. ✅ Wait for PlatformIO to initialize
4. ✅ Click PlatformIO icon (left sidebar)
5. ✅ Click Build → Wait → Click Upload
6. ✅ Done! Your ESP32 is running your code!

---

**Still having issues?** Make sure:
- ✅ PlatformIO IDE extension is installed and enabled
- ✅ You opened the `Arduino_code` folder (not parent)
- ✅ `platformio.ini` file exists
- ✅ ESP32 is connected via USB
- ✅ COM port is correct in `platformio.ini`

