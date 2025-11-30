# PlatformIO Setup Guide for ESP32 in Cursor

PlatformIO is a professional development platform for embedded systems. It's better than the Arduino extension for ESP32 projects!

## Step 1: Install PlatformIO Extension

1. Open Cursor
2. Press `Ctrl+Shift+X` to open Extensions
3. Search for **"PlatformIO IDE"** 
4. Install it (by PlatformIO)
5. **Restart Cursor** after installation

## Step 2: Open Your Project

1. Open the `Arduino_code` folder in Cursor
   - File → Open Folder → Select `Arduino_code` directory
   - OR use the PlatformIO icon in the left sidebar

2. PlatformIO will automatically detect the `platformio.ini` file

## Step 3: Install Libraries (Automatic)

PlatformIO will automatically download all libraries listed in `platformio.ini` when you build:

- LVGL (graphics library)
- TFT_eSPI (display driver)
- XPT2046_Touchscreen
- ArduinoJson
- Adafruit BME280 Library
- Adafruit Unified Sensor

**First build will take a few minutes** as it downloads everything.

## Step 4: Configure COM Port

1. Open `platformio.ini`
2. Find the line: `upload_port = COM7`
3. Change `COM7` to your actual COM port
   - Check Device Manager (Windows) to find your ESP32 port
   - Or use: `pio device list` in terminal

## Step 5: Build and Upload

### Method 1: Using PlatformIO Toolbar (Easiest)

Look for the PlatformIO icon in the left sidebar (alien head icon). Then:

1. **Build**: Click the checkmark (✓) icon at the bottom
2. **Upload**: Click the arrow (→) icon
3. **Serial Monitor**: Click the plug icon

### Method 2: Using Command Palette

1. Press `Ctrl+Shift+P`
2. Type:
   - `PlatformIO: Build` - Compile your code
   - `PlatformIO: Upload` - Upload to ESP32
   - `PlatformIO: Serial Monitor` - Open serial monitor
   - `PlatformIO: Clean` - Clean build files

### Method 3: Using Terminal

Open terminal in Cursor (`Ctrl+`` ` or View → Terminal) and run:

```powershell
# Navigate to Arduino_code directory
cd Arduino_code

# Build the project
pio run

# Upload to ESP32 (adjust COM port if needed)
pio run --target upload

# Open serial monitor
pio device monitor
```

## Quick Reference

| Action | Shortcut/Command |
|--------|------------------|
| Build | `Ctrl+Alt+B` or `pio run` |
| Upload | `Ctrl+Alt+U` or `pio run --target upload` |
| Serial Monitor | `Ctrl+Alt+S` or `pio device monitor` |
| Clean | `pio run --target clean` |

## Project Structure

```
Arduino_code/
├── platformio.ini      # Configuration file
├── src/
│   └── main.cpp        # Your main code (converted from .ino)
└── .pio/               # Build files (auto-generated)
```

## Troubleshooting

### "Port not found" Error
- Check Device Manager for the correct COM port
- Update `upload_port` in `platformio.ini`
- Make sure ESP32 is connected via USB

### Library Not Found
- PlatformIO downloads libraries automatically on first build
- If issues persist, run: `pio lib install <library-name>`
- Check `platformio.ini` has correct library names

### Build Errors
- Make sure ESP32 platform is installed (auto-installed on first build)
- Check all library names in `platformio.ini` are correct
- Try: `pio run --target clean` then rebuild

### Serial Monitor Not Working
- Check baud rate matches (115200 in code)
- Make sure no other program is using the COM port
- Try: `pio device monitor --baud 115200`

## Advantages of PlatformIO

✅ **Better library management** - Automatic dependency resolution  
✅ **Faster builds** - Optimized compilation  
✅ **Better debugging** - Built-in debugger support  
✅ **Multiple frameworks** - Arduino, ESP-IDF, etc.  
✅ **Professional workflow** - Similar to modern IDEs  

## Notes

- The `src/main.cpp` file is your main code (converted from `.ino` format)
- PlatformIO automatically handles the Arduino framework
- All libraries are managed in `platformio.ini`
- Build files are in `.pio/` folder (can be deleted, will regenerate)

---

**Need Help?** Check PlatformIO documentation: https://docs.platformio.org/

