# Installation Guide - DMR828S Library

Complete instructions for installing the DMR828S library in Arduino IDE.

## Table of Contents

1. [Arduino Library Manager (Easiest)](#method-1-arduino-library-manager)
2. [ZIP File Installation](#method-2-zip-file-installation)
3. [Manual Installation](#method-3-manual-installation)
4. [Verification](#verification)
5. [Troubleshooting](#troubleshooting)

---

## Method 1: Arduino Library Manager

**This is the recommended method - simplest and most automatic.**

### Step-by-Step

#### 1. Open Arduino IDE
- Launch Arduino IDE on your computer

#### 2. Open Library Manager
- Click: **Sketch** (top menu) → **Include Library** → **Manage Libraries**

Or use keyboard shortcut: `Ctrl+Shift+I` (Windows/Linux) or `Cmd+Shift+I` (Mac)

#### 3. Search for DMR828S
- In the search box that appears, type: **DMR828S**
- The library should appear in the results

#### 4. Install
- Click the **DMR828S** entry
- Click the blue **Install** button
- Wait for the installation to complete

#### 5. Success!
- You'll see a notification: "Installed"
- The library is now ready to use

### Usage After Installation

```cpp
#include "DMR828S.h"  // Library automatically available

DMR828S dmr(Serial2);
```

---

## Method 2: ZIP File Installation

**Use this if Library Manager isn't available or you want a specific version.**

### Step-by-Step

#### 1. Download the ZIP
- Go to: https://github.com/yourname/DMR828S
- Click **Code** (green button) → **Download ZIP**
- Save the file to your computer

#### 2. Import into Arduino
- Open Arduino IDE
- Click: **Sketch** → **Include Library** → **Add .ZIP Library...**

Or: **Sketch** → **Include Library** → **Manage Libraries** → Click gear icon → **Add .ZIP library**

#### 3. Select the ZIP File
- Navigate to where you saved the ZIP
- Select `DMR828s-Library-main.zip` (or similar name)
- Click **Open**

#### 4. Arduino Processes
- Arduino IDE will extract and install automatically
- You'll see a notification when complete

#### 5. Restart Arduino IDE
- Close and reopen Arduino IDE to ensure it's fully loaded

### Usage After Installation

The library will now appear in:
**Sketch → Include Library** (scroll down to see DMR828S)

```cpp
#include "DMR828S.h"
```

---

## Method 3: Manual Installation

**Use this for advanced users or if other methods don't work.**

### Step-by-Step

#### 1. Download/Extract Repository
- Download the repository (ZIP) or clone it with Git
- Extract to a temporary location if ZIP

#### 2. Locate Your Arduino Libraries Folder

**Windows:**
```
C:\Users\YourUsername\Documents\Arduino\libraries
```

**macOS:**
```
~/Documents/Arduino/libraries
```

**Linux:**
```
~/Arduino/libraries
```

#### 3. Create Libraries Folder (if needed)
- If the `libraries` folder doesn't exist, create it

#### 4. Copy/Move the Library
- Copy the entire `DMR828s-Library` folder (not just the contents)
- Paste into your `libraries` folder
- Result should look like:
  ```
  ~/Arduino/libraries/DMR828s-Library/
  ├── src/
  ├── examples/
  ├── library.json
  ├── keywords.txt
  └── README.md
  ```

#### 5. Rename Folder (if needed)
- The folder must be named `DMR828S` (case-sensitive on Linux)
- If it's named `DMR828s-Library`, rename it to `DMR828S`

#### 6. Restart Arduino IDE
- Close Arduino IDE completely
- Reopen it
- The library should now appear in the Include Library menu

---

## Verification

### Test if Installation Worked

#### 1. Open Arduino IDE

#### 2. Create New Sketch
- **File → New**

#### 3. Include the Library
- Type or paste:
```cpp
#include "DMR828S.h"

void setup() {
  Serial.begin(115200);
  
  DMR828S dmr(Serial2);
  dmr.begin(57600);
  
  Serial.println("DMR828S library loaded successfully!");
}

void loop() {
}
```

#### 4. Verify Compilation
- Click **Sketch → Verify/Compile** (✓ button)
- If no errors: Installation successful! ✓
- If errors: See troubleshooting below

#### 5. Check Library Menu
- Click **Sketch → Include Library**
- Scroll down and look for **DMR828S**
- Should be listed there

---

## Troubleshooting

### "Library not found" Error

**Problem:** Compiler says `#include "DMR828S.h"` file not found

**Solutions:**

1. **Verify installation location**
   - Check that library is in correct folder (see Method 3, step 4)
   - Folder must be named exactly `DMR828S`

2. **Restart Arduino IDE**
   - Close completely
   - Reopen
   - Arduino re-scans libraries on startup

3. **Check for spaces in path**
   - Some systems don't like spaces in folder names
   - Make sure folder path has no spaces

4. **Manual refresh**
   - Go to: Sketch → Include Library → Rescan Libraries
   - Wait 30 seconds
   - Try again

### Compilation Errors

**Problem:** Code compiles but with many errors

**Solutions:**

1. **Check board selection**
   - Go to: **Tools → Board**
   - Select your board (ESP32, Arduino Mega, etc.)

2. **Check port selection**
   - Go to: **Tools → Port**
   - Select your COM port or `/dev/ttyUSB0`

3. **Library conflicts**
   - Check if you have multiple DMR libraries installed
   - Remove duplicates: Sketch → Include Library → Manage Libraries
   - Search for "DMR" and uninstall any duplicates

4. **Arduino IDE version**
   - Update Arduino IDE: **Help → Check for Updates**
   - Minimum version: Arduino IDE 1.8.0

### Library Manager Search Returns Nothing

**Problem:** Library doesn't appear when searching in Library Manager

**Possible causes:**
1. Library not yet in official Arduino repository (use Method 2 instead)
2. Typo in search (search for "DMR828S" exactly)
3. Arduino Library Manager hasn't updated yet

**Solution:** Use Method 2 (ZIP Installation) instead

### Multiple Versions Installed

**Problem:** Library appears multiple times in Include Library menu

**Solution:**
1. Go to: **Sketch → Include Library → Manage Libraries**
2. Search for "DMR828S"
3. Select each duplicate version
4. Click "Remove" button
5. Keep only the latest version
6. Restart Arduino IDE

---

## What Gets Installed

After successful installation, you'll have:

```
~/Arduino/libraries/DMR828S/
├── src/                              ← Library source code
│   ├── DMR828S.h
│   ├── DMR828S.cpp
│   ├── DMR828S_utils.h
│   └── DMR828S_utils.cpp
│
├── examples/                         ← 7 complete examples
│   ├── 01_BasicSetup/
│   ├── 02_VoiceCalls/
│   ├── 03_SMSMessaging/
│   ├── 04_ChannelConfiguration/
│   ├── 05_StatusMonitoring/
│   ├── 06_EmergencyFeatures/
│   └── 07_CompleteWalkieTalkie/
│
├── library.json                      ← Library metadata
├── keywords.txt                      ← IDE syntax highlighting
├── README.md                         ← Main documentation
└── ... (other documentation files)
```

---

## Using the Library

### After Installation

1. **Include the header**
   ```cpp
   #include "DMR828S.h"
   ```

2. **Create instance**
   ```cpp
   DMR828S dmr(Serial2);  // or Serial1, etc.
   ```

3. **Initialize in setup()**
   ```cpp
   void setup() {
     dmr.begin(57600);  // 57600 baud rate
   }
   ```

4. **Update in loop()**
   ```cpp
   void loop() {
     dmr.update();  // Must be called regularly
   }
   ```

### Find Examples

After installation, view included examples:
- **File → Examples** (scroll down to see DMR828S)
- Or visit: **Sketch → Include Library → Manage Libraries**
- Click on DMR828S → "Examples" tab

---

## Getting Help

### If Installation Fails

1. **Check the README**
   - File → Examples → DMR828S → README
   - Has detailed documentation

2. **Check QUICKSTART.md**
   - Quick reference guide
   - Common commands and setup

3. **Check ORGANIZATION.md**
   - Library structure and overview

4. **Review Examples**
   - Start with `01_BasicSetup`
   - Each has detailed comments

---

## Next Steps

After successful installation:

1. ✅ Install complete
2. 📖 Read QUICKSTART.md
3. 🚀 Open examples/01_BasicSetup
4. 📤 Upload and test
5. 💡 Check EXAMPLES_GUIDE.md for learning path

---

**Happy building! 📡**

Questions? Check the documentation files included in the library.
