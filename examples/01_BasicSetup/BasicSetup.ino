/*
  DMR828S Basic Setup Example
  
  This example demonstrates the basic initialization and setup of the DMR828S module.
  It's the starting point for using the library.
  
  Hardware:
  - ESP32 or Arduino board with UART
  - DMR828S module connected to Serial2 (or your chosen serial port)
  
  Wiring:
  - DMR828S TX -> RX2 (GPIO 16 on ESP32)
  - DMR828S RX -> TX2 (GPIO 17 on ESP32)
  - DMR828S GND -> GND
  - DMR828S VCC -> 5V
*/

#include "DMR828S.h"

// Create DMR instance using Serial2
DMR828S dmr(Serial2);

void setup() {
  // Initialize serial communication for debugging
  Serial.begin(115200);
  Serial.println("\n\nDMR828S Basic Setup Example");
  Serial.println("============================\n");
  
  // Initialize DMR828S module
  // Parameters: Serial port, baud rate (optional, default 57600)
  dmr.begin(57600);
  
  // Enable debug output for troubleshooting
  dmr.enableDebug(true);
  
  Serial.println("Waiting for module to initialize...");
  delay(2000);
  
  // Set basic configuration
  Serial.println("\nConfiguring module...");
  
  // Set Radio ID (unique identifier for this device)
  dmr.setRadioID(0x000001);
  Serial.println("Radio ID set to: 0x000001");
  
  // Set Channel (1-16)
  dmr.setChannel(1);
  Serial.println("Channel set to: 1");
  
  // Set Volume (1-9)
  dmr.setVolume(5);
  Serial.println("Volume set to: 5");
  
  // Set DMR Color Code (0-15)
  dmr.setColorCode(1);
  Serial.println("Color Code set to: 1");
  
  // Set Time Slot (1-2, for DMR dual time slot)
  dmr.setTimeSlot(1);
  Serial.println("Time Slot set to: 1");
  
  Serial.println("\nSetup complete!");
  Serial.println("Module is ready for operation.");
  Serial.println("\nMonitor serial output for status updates...");
}

void loop() {
  // Keep the module updated
  // This function handles incoming data and events
  dmr.update();
  
  // Check module status every 5 seconds
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 5000) {
    lastCheck = millis();
    
    // Get current status
    DMRModuleStatus status = dmr.getModuleStatus();
    
    switch(status) {
      case STATUS_RECEIVING:
        Serial.println("Status: RECEIVING");
        break;
      case STATUS_TRANSMITTING:
        Serial.println("Status: TRANSMITTING");
        break;
      case STATUS_STANDBY:
        Serial.println("Status: STANDBY");
        break;
      default:
        Serial.println("Status: UNKNOWN");
    }
    
    // Get RSSI (signal strength)
    uint8_t rssi = dmr.getRSSI();
    Serial.println("RSSI: " + String(rssi));
  }
  
  delay(100);
}

/*
  KEY PARAMETERS EXPLAINED:
  
  1. Radio ID (0x000001 - 0xFFFFFF):
     - Unique 24-bit identifier for this radio
     - Used for calls and messaging
     - Example: 0x000001 is radio ID 1
  
  2. Channel (1-16):
     - Selects which frequency channel to use
     - Channels are pre-configured in the module
  
  3. Volume (1-9):
     - Speaker volume level
     - 1 = minimum, 9 = maximum
     - Default usually 5
  
  4. Color Code (0-15):
     - DMR color code for the talk group
     - Devices with different color codes won't hear each other
     - Common values: 0, 1, 2
  
  5. Time Slot (1-2):
     - DMR uses 2 time slots per frequency
     - Set to 1 or 2 depending on your talk group
     - Newer modules may support additional slots
  
  STATUS VALUES:
  - STATUS_RECEIVING: Module is receiving a signal
  - STATUS_TRANSMITTING: Module is actively transmitting
  - STATUS_STANDBY: Module is idle, ready to use
  
  NEXT STEPS:
  - See 02_VoiceCalls example for making calls
  - See 03_SMSMessaging example for sending messages
  - See 04_ChannelConfiguration for frequency settings
*/
