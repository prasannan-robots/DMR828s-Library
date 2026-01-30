# Installation Quick Reference

## 3 Ways to Install

### 🟢 Method 1: Library Manager (Best)
```
1. Sketch → Include Library → Manage Libraries
2. Search: DMR828S
3. Click Install
4. Done!
```

### 🟡 Method 2: ZIP File
```
1. Download ZIP from GitHub
2. Sketch → Include Library → Add .ZIP Library
3. Select the ZIP file
4. Done!
```

### 🔵 Method 3: Manual
```
Copy folder to: ~/Arduino/libraries/DMR828S
Restart Arduino IDE
```

---

## Library Locations

**Windows**
```
C:\Users\YourName\Documents\Arduino\libraries
```

**macOS**
```
~/Documents/Arduino/libraries
```

**Linux**
```
~/Arduino/libraries
```

---

## Verify Installation

1. Open Arduino IDE
2. Sketch → Include Library
3. Scroll down - should see **DMR828S**
4. Click on it - examples will appear

---

## First Sketch

```cpp
#include "DMR828S.h"

DMR828S dmr(Serial2);

void setup() {
  dmr.begin(57600);
  Serial.begin(115200);
}

void loop() {
  dmr.update();
}
```

---

## Troubleshooting

| Problem | Solution |
|---------|----------|
| Library not found | Restart Arduino IDE |
| Multiple versions | Remove duplicates via Library Manager |
| Compilation errors | Select correct board (Tools → Board) |
| Nothing in Library Manager | Use ZIP installation instead |

---

**For detailed help:** See INSTALL.md
