# 🚀 Quick Start Guide - Run Your ESP32 Code

## Step 1: Install PlatformIO Extension

1. **Open Extensions**: Press `Ctrl+Shift+X`
2. **Search**: Type "PlatformIO IDE"
3. **Install**: Click Install on "PlatformIO IDE" by PlatformIO
4. **Restart**: Restart Cursor when prompted

## Step 2: Verify COM Port

Your ESP32 should be connected via USB. Check which COM port it's using:

**Option A: Using PlatformIO**
- After installing PlatformIO, click the PlatformIO icon (alien head) in left sidebar
- Click "PIO Home" → "Devices"
- Look for your ESP32 device and note the COM port

**Option B: Using Windows Device Manager**
- Press `Win+X` → Device Manager
- Look under "Ports (COM & LPT)"
- Find your ESP32 (might show as "USB Serial Port" or "CP2102" or "CH340")
- Note the COM number (e.g., COM3, COM7, COM8)

**Option C: Using Command Line**
```powershell
pio device list
```

## Step 3: Update COM Port (if needed)

1. Open `platformio.ini`
2. Find line 12: `upload_port = COM7`
3. Change `COM7` to your actual COM port (from Step 2)

## Step 4: Build and Upload

### Method 1: Using PlatformIO Sidebar (Easiest) ⭐

1. **Open PlatformIO**: Click the PlatformIO icon (alien head) in the left sidebar
2. **Open Project**: Under "PROJECT TASKS" → `esp32dev` → expand it
3. **Build**: Click `General` → `Build` (or press `Ctrl+Alt+B`)
   - Wait for "SUCCESS" message
   - First build takes 2-5 minutes (downloads libraries)
4. **Upload**: Click `General` → `Upload` (or press `Ctrl+Alt+U`)
   - Wait for "SUCCESS" message
   - Your ESP32 will restart and run the code!

### Method 2: Using Command Palette

1. Press `Ctrl+Shift+P`
2. Type and select:
   - `PlatformIO: Build` - to compile
   - `PlatformIO: Upload` - to upload to ESP32
   - `PlatformIO: Serial Monitor` - to see output

### Method 3: Using Terminal

Open terminal (`Ctrl+`` `) and run:

```powershell
cd Arduino_code

# Build the project
pio run

# Upload to ESP32
pio run --target upload

# Open serial monitor (optional)
pio device monitor
```

## Step 5: View Serial Output (Optional)

To see debug messages from your ESP32:

1. Click PlatformIO icon → `esp32dev` → `Monitor`
2. Or press `Ctrl+Alt+S`
3. Or use terminal: `pio device monitor`

You should see:
- WiFi connection status
- Sensor readings
- HTTP POST confirmations

## Troubleshooting

### ❌ "Port COM7 not found"
- Check your COM port (Step 2)
- Update `upload_port` in `platformio.ini`
- Make sure ESP32 is connected via USB

### ❌ "Build failed" or "Library not found"
- First build downloads everything automatically
- Wait for it to finish (2-5 minutes)
- If it fails, try: `pio run --target clean` then rebuild

### ❌ "Upload failed"
- Press and hold BOOT button on ESP32
- Click Upload
- Release BOOT button when upload starts
- Some ESP32 boards need this for first upload

### ❌ "Permission denied" or "Access denied"
- Close Arduino IDE if it's open
- Close any other programs using the COM port
- Try a different USB cable/port

## Success Indicators ✅

When upload succeeds, you'll see:
```
*** [upload] Success
```

Your ESP32 will:
- Connect to WiFi
- Display sensor data on the screen
- Send data to your server every second
- Log data to SD card

## Quick Commands Reference

| Action | Keyboard Shortcut | Command |
|--------|------------------|---------|
| Build | `Ctrl+Alt+B` | `pio run` |
| Upload | `Ctrl+Alt+U` | `pio run --target upload` |
| Serial Monitor | `Ctrl+Alt+S` | `pio device monitor` |
| Clean | - | `pio run --target clean` |

---

**Need help?** Check the full guide: `PLATFORMIO_SETUP.md`

