/*
  DMR828S Emergency Features Example
  
  This example demonstrates:
  - Sending emergency alarms
  - Emergency call handling
  - Emergency contact management
  - Priority emergency transmission
*/

#include "DMR828S.h"

DMR828S dmr(Serial2);

// Emergency configuration
#define EMERGENCY_GROUP_ID  0x000001
#define EMERGENCY_CONTACT   0xFFFFFF  // Broadcast
#define EMERGENCY_PIN       5         // GPIO for emergency button

// Emergency state tracking
bool emergencyActive = false;
unsigned long emergencyStartTime = 0;
const unsigned long EMERGENCY_DURATION = 120000; // 2 minutes max

// Emergency message history
struct EmergencyEvent {
  unsigned long timestamp;
  uint32_t fromID;
  const char* description;
};

const int MAX_EVENTS = 10;
EmergencyEvent events[MAX_EVENTS];
int eventCount = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("\n\nDMR828S Emergency Features Example");
  Serial.println("===================================\n");
  
  // Initialize DMR module
  dmr.begin(57600);
  dmr.enableDebug(false);
  
  // Basic configuration
  dmr.setRadioID(0x000001);
  dmr.setChannel(1);
  dmr.setVolume(7);
  dmr.setColorCode(1);
  dmr.setTimeSlot(1);
  
  // Set emergency callbacks
  dmr.setEmergencyAlarmCallback(onEmergencyAlarm);
  dmr.setEmergencyEndCallback(onEmergencyEnd);
  
  // Set up emergency button
  pinMode(EMERGENCY_PIN, INPUT_PULLUP);
  
  Serial.println("Emergency Features Initialized");
  Serial.println("Emergency Button: GPIO " + String(EMERGENCY_PIN));
  Serial.println("\nType 'h' for help\n");
  
  logEvent("System", "Emergency system ready");
}

void loop() {
  dmr.update();
  
  // Check emergency button
  if (digitalRead(EMERGENCY_PIN) == LOW) {
    delay(50); // Debounce
    if (digitalRead(EMERGENCY_PIN) == LOW) {
      Serial.println("\n*** EMERGENCY BUTTON PRESSED ***");
      if (!emergencyActive) {
        triggerEmergency();
      } else {
        cancelEmergency();
      }
      // Wait for button release
      while (digitalRead(EMERGENCY_PIN) == LOW) {
        delay(10);
      }
      delay(300); // Debounce release
    }
  }
  
  // Monitor emergency duration
  if (emergencyActive && (millis() - emergencyStartTime > EMERGENCY_DURATION)) {
    Serial.println("\nEmergency timeout - Auto-canceling...");
    cancelEmergency();
  }
  
  // Handle serial input
  if (Serial.available()) {
    handleCommand();
  }
  
  delay(50);
}

/*
  TRIGGER EMERGENCY ALARM
  This sends an emergency signal to all radios
*/
void triggerEmergency() {
  if (emergencyActive) {
    Serial.println("Emergency already active!");
    return;
  }
  
  emergencyActive = true;
  emergencyStartTime = millis();
  
  Serial.println("\n========================================");
  Serial.println("*** EMERGENCY ALARM ACTIVATED ***");
  Serial.println("========================================");
  Serial.println("Time: " + String(millis() / 1000) + " seconds");
  Serial.println("Sending emergency broadcast to all units...\n");
  
  // Send emergency alarm
  // Broadcast to all units
  dmr.sendEmergencyAlarm(EMERGENCY_CONTACT);
  
  // Also send SMS to emergency group
  dmr.sendSMS(EMERGENCY_GROUP_ID, "EMERGENCY!", true);
  
  logEvent("System", "Emergency alarm triggered");
}

/*
  CANCEL EMERGENCY
  Stops the emergency transmission
*/
void cancelEmergency() {
  if (!emergencyActive) {
    Serial.println("No active emergency to cancel.");
    return;
  }
  
  emergencyActive = false;
  unsigned long duration = millis() - emergencyStartTime;
  
  Serial.println("\n========================================");
  Serial.println("*** EMERGENCY CANCELLED ***");
  Serial.println("========================================");
  Serial.println("Duration: " + String(duration / 1000) + " seconds");
  Serial.println("Sending all-clear message...\n");
  
  // Send all-clear signal
  dmr.sendSMS(EMERGENCY_GROUP_ID, "EMERGENCY CANCELLED", true);
  
  logEvent("System", "Emergency cancelled");
}

/*
  CALLBACK: Called when emergency alarm is received from another unit
*/
void onEmergencyAlarm(uint32_t fromID) {
  Serial.println("\n!!! EMERGENCY ALARM RECEIVED !!!");
  Serial.println("From Unit: 0x" + String(fromID, HEX));
  Serial.println("Time: " + String(millis() / 1000) + " seconds");
  Serial.println("");
  
  // Automatic response: acknowledge and relay
  Serial.println("Auto-response: ACKNOWLEDGING emergency alert...");
  
  // Send acknowledgment SMS
  String ackMsg = "ACK: Emergency received from 0x" + String(fromID, HEX);
  dmr.sendSMS(EMERGENCY_GROUP_ID, "EMERGENCY ALERT!", true);
  
  logEvent("Received", "Emergency from 0x" + String(fromID, HEX));
}

/*
  CALLBACK: Called when emergency transmission ends
*/
void onEmergencyEnd() {
  Serial.println("\n*** EMERGENCY TRANSMISSION ENDED ***\n");
  logEvent("System", "Emergency transmission ended");
}

/*
  SEND EMERGENCY TO SPECIFIC CONTACT
*/
void sendEmergencyToContact(uint32_t contactID) {
  Serial.println("\nSending emergency alert to: 0x" + String(contactID, HEX));
  dmr.sendEmergencyAlarm(contactID);
  
  logEvent("Alert", "Emergency sent to 0x" + String(contactID, HEX));
}

/*
  SEND EMERGENCY MESSAGE (TEXT)
*/
void sendEmergencyMessage(const char* message) {
  Serial.println("\nSending emergency message: " + String(message));
  dmr.sendSMS(EMERGENCY_GROUP_ID, message, true);
  
  logEvent("Message", message);
}

/*
  CONFIRM EMERGENCY STATUS
*/
void confirmEmergency() {
  Serial.println("\n--- Emergency Status ---");
  Serial.println("Active: " + String(emergencyActive ? "YES" : "NO"));
  
  if (emergencyActive) {
    unsigned long elapsed = millis() - emergencyStartTime;
    Serial.println("Duration: " + String(elapsed / 1000) + " seconds");
    Serial.println("Remaining: " + String((EMERGENCY_DURATION - elapsed) / 1000) + " seconds");
  }
  
  Serial.println("");
}

/*
  LOG EVENT TO HISTORY
*/
void logEvent(const char* source, const char* description) {
  if (eventCount >= MAX_EVENTS) {
    // Shift events
    for (int i = 0; i < MAX_EVENTS - 1; i++) {
      events[i] = events[i + 1];
    }
    eventCount = MAX_EVENTS - 1;
  }
  
  events[eventCount].timestamp = millis();
  events[eventCount].fromID = dmr.getRadioID();
  events[eventCount].description = description;
  
  eventCount++;
}

/*
  DISPLAY EVENT LOG
*/
void displayEventLog() {
  Serial.println("\n--- Emergency Event Log ---");
  
  if (eventCount == 0) {
    Serial.println("No events logged.");
    return;
  }
  
  for (int i = 0; i < eventCount; i++) {
    unsigned long secs = events[i].timestamp / 1000;
    Serial.println(String(i + 1) + ". [" + String(secs) + "s] " + events[i].description);
  }
  
  Serial.println("");
}

/*
  HANDLE SERIAL COMMANDS
*/
void handleCommand() {
  String input = Serial.readStringUntil('\n');
  input.trim();
  input.toLowerCase();
  
  if (input.length() == 0) return;
  
  if (input.length() == 1) {
    switch(input[0]) {
      case 'h':
        printMenu();
        break;
      case 't':
        triggerEmergency();
        break;
      case 'c':
        cancelEmergency();
        break;
      case 's':
        confirmEmergency();
        break;
      case 'l':
        displayEventLog();
        break;
      default:
        Serial.println("Unknown command. Type 'h' for help.");
    }
    return;
  }
  
  if (input.startsWith("msg ")) {
    String msg = input.substring(4);
    sendEmergencyMessage(msg.c_str());
  }
  else if (input.startsWith("send ")) {
    String hexStr = input.substring(5);
    uint32_t contactID = (uint32_t)strtol(hexStr.c_str(), NULL, 16);
    sendEmergencyToContact(contactID);
  }
  else {
    Serial.println("Unknown command. Type 'h' for help.");
  }
}

/*
  PRINT COMMAND MENU
*/
void printMenu() {
  Serial.println("\n========= EMERGENCY FEATURES MENU =========");
  Serial.println("t               - Trigger emergency alarm");
  Serial.println("c               - Cancel emergency");
  Serial.println("s               - Show emergency status");
  Serial.println("l               - Show event log");
  Serial.println("");
  Serial.println("msg <text>      - Send emergency message");
  Serial.println("                  Example: msg SOS - Unit disabled");
  Serial.println("");
  Serial.println("send <hex_id>   - Send emergency to specific unit");
  Serial.println("                  Example: send 2");
  Serial.println("");
  Serial.println("h               - Show this help menu");
  Serial.println("============================================\n");
}

/*
  EMERGENCY FEATURES EXPLANATION:
  
  EMERGENCY ALARM:
  - Highest priority transmission
  - Broadcasts to all units on the network
  - Alerts responders immediately
  - Includes location and unit ID when possible
  
  ACTIVATION METHODS:
  1. Emergency button (GPIO)
  2. Voice command
  3. Serial command
  4. Programmatic trigger
  
  AUTO-FEATURES:
  - Automatic text alerts
  - Event logging with timestamps
  - Duration limits (default 2 minutes)
  - Acknowledgment tracking
  
  EMERGENCY PRIORITIES:
  1. SOS/Emergency button (highest)
  2. Emergency SMS
  3. Regular calls
  4. Normal SMS (lowest)
  
  RESPONSE TIME:
  - Emergency transmissions take priority
  - All other traffic is paused
  - Emergency duration is monitored
  - Auto-cancel if manual cancellation fails
*/
