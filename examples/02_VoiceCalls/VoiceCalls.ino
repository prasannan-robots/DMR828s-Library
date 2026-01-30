/*
  DMR828S Voice Calls Example
  
  This example demonstrates how to make voice calls:
  - Private calls (one-to-one)
  - Group calls (one-to-many)
  - All calls (all users on the network)
  - Handling incoming calls
*/

#include "DMR828S.h"

DMR828S dmr(Serial2);

// Contact definitions (hex format)
#define CONTACT_FRIEND  0x000002
#define CONTACT_GROUP   0x000100
#define CONTACT_ALL     0xFFFFFF

// Call state tracking
bool inCall = false;
unsigned long callStartTime = 0;
const unsigned long MAX_CALL_DURATION = 60000; // 60 seconds max

void setup() {
  Serial.begin(115200);
  Serial.println("\n\nDMR828S Voice Calls Example");
  Serial.println("=============================\n");
  
  // Initialize DMR module
  dmr.begin(57600);
  dmr.enableDebug(false); // Set to true for debugging
  
  // Configure radio
  dmr.setRadioID(0x000001);
  dmr.setChannel(1);
  dmr.setVolume(6);
  dmr.setColorCode(1);
  dmr.setTimeSlot(1);
  
  // Set up event callbacks
  dmr.setCallReceivedCallback(onCallReceived);
  dmr.setCallEndedCallback(onCallEnded);
  
  // Print help menu
  printMenu();
  
  Serial.println("\nListening for incoming calls...");
}

void loop() {
  // Keep module updated
  dmr.update();
  
  // Monitor call duration
  if (inCall && (millis() - callStartTime > MAX_CALL_DURATION)) {
    Serial.println("\nMax call duration reached. Ending call...");
    dmr.stopCall();
  }
  
  // Handle serial input
  if (Serial.available()) {
    handleSerialInput();
  }
  
  delay(50);
}

/*
  MAKE A PRIVATE CALL
  Calls a specific person by their radio ID
*/
void makePrivateCall(uint32_t contactID) {
  if (inCall) {
    Serial.println("Already in a call. Hang up first.");
    return;
  }
  
  Serial.println("\nInitiating PRIVATE CALL to: 0x" + String(contactID, HEX));
  
  // Start the call
  dmr.startCall(CALL_PRIVATE, contactID);
  
  inCall = true;
  callStartTime = millis();
}

/*
  MAKE A GROUP CALL
  Calls all members of a talk group
*/
void makeGroupCall(uint32_t groupID) {
  if (inCall) {
    Serial.println("Already in a call. Hang up first.");
    return;
  }
  
  Serial.println("\nInitiating GROUP CALL to: 0x" + String(groupID, HEX));
  
  // Start group call
  dmr.startCall(CALL_GROUP, groupID);
  
  inCall = true;
  callStartTime = millis();
}

/*
  MAKE AN ALL CALL
  Calls all radios on the network (be careful with this!)
*/
void makeAllCall() {
  if (inCall) {
    Serial.println("Already in a call. Hang up first.");
    return;
  }
  
  Serial.println("\nInitiating ALL CALL (broadcast to all radios)");
  
  dmr.startCall(CALL_ALL, 0xFFFFFF);
  
  inCall = true;
  callStartTime = millis();
}

/*
  END CURRENT CALL
*/
void endCall() {
  if (!inCall) {
    Serial.println("No active call to end.");
    return;
  }
  
  Serial.println("\nEnding call...");
  dmr.stopCall();
  
  inCall = false;
  unsigned long duration = millis() - callStartTime;
  Serial.println("Call duration: " + String(duration / 1000) + " seconds");
}

/*
  CALLBACK: Called when incoming call is received
*/
void onCallReceived(const DMRCallInfo &callInfo) {
  Serial.println("\n*** INCOMING CALL ***");
  Serial.println("From: 0x" + String(callInfo.contactID, HEX));
  Serial.println("Type: " + String(callInfo.callType == CALL_PRIVATE ? "PRIVATE" : "GROUP"));
  
  // Automatically answer (uncomment to enable auto-answer)
  // Serial.println("Auto-answering...");
  // dmr.answerCall(); // Note: Depending on implementation
  
  Serial.println("Use 'a' to answer or wait for caller to finish");
}

/*
  CALLBACK: Called when call ends
*/
void onCallEnded() {
  Serial.println("\n*** CALL ENDED ***");
  inCall = false;
}

/*
  SERIAL COMMAND HANDLER
*/
void handleSerialInput() {
  String input = Serial.readStringUntil('\n');
  input.trim();
  input.toLowerCase();
  
  if (input.length() == 0) return;
  
  // Single character commands
  if (input.length() == 1) {
    char cmd = input[0];
    
    switch(cmd) {
      case 'h': // Help
        printMenu();
        break;
      
      case 's': // Status
        printCallStatus();
        break;
      
      case 'e': // End call
        endCall();
        break;
      
      default:
        Serial.println("Unknown command. Type 'h' for help.");
    }
    return;
  }
  
  // Multi-character commands
  if (input.startsWith("priv ")) {
    String hexStr = input.substring(5);
    uint32_t contactID = (uint32_t)strtol(hexStr.c_str(), NULL, 16);
    makePrivateCall(contactID);
  }
  else if (input.startsWith("group ")) {
    String hexStr = input.substring(6);
    uint32_t groupID = (uint32_t)strtol(hexStr.c_str(), NULL, 16);
    makeGroupCall(groupID);
  }
  else if (input == "all") {
    makeAllCall();
  }
  else {
    Serial.println("Unknown command. Type 'h' for help.");
  }
}

/*
  PRINT COMMAND MENU
*/
void printMenu() {
  Serial.println("\n========== VOICE CALLS MENU ==========");
  Serial.println("priv <hex_id>   - Make private call");
  Serial.println("                  Example: priv 2     (calls 0x000002)");
  Serial.println("                  Example: priv 123AB (calls 0x0123AB)");
  Serial.println("");
  Serial.println("group <hex_id>  - Make group call");
  Serial.println("                  Example: group 100   (group call to 0x000100)");
  Serial.println("");
  Serial.println("all             - Make all call (broadcasts to all)");
  Serial.println("                  WARNING: Use carefully!");
  Serial.println("");
  Serial.println("s               - Show current call status");
  Serial.println("e               - End current call");
  Serial.println("h               - Show this help menu");
  Serial.println("=======================================\n");
}

/*
  PRINT CALL STATUS
*/
void printCallStatus() {
  Serial.println("\n--- Call Status ---");
  if (inCall) {
    unsigned long duration = millis() - callStartTime;
    Serial.println("Status: IN CALL");
    Serial.println("Duration: " + String(duration / 1000) + " seconds");
  } else {
    Serial.println("Status: IDLE (no active call)");
  }
  
  DMRModuleStatus status = dmr.getModuleStatus();
  Serial.println("Module Status: " + String(status == STATUS_RECEIVING ? "RECEIVING" :
                                             status == STATUS_TRANSMITTING ? "TRANSMITTING" :
                                             "STANDBY"));
  Serial.println("");
}

/*
  CALL TYPES EXPLAINED:
  
  1. CALL_PRIVATE (0x01):
     - One-to-one private call
     - Only the recipient hears the call
     - Example: Private conversation between two users
  
  2. CALL_GROUP (0x02):
     - One-to-many group call
     - All members of the group hear the call
     - Example: Team communication on a specific group
  
  3. CALL_ALL (0x04):
     - Broadcast to everyone
     - All radios on the network receive it
     - Use sparingly to avoid congestion
  
  IMPORTANT NOTES:
  - Only one call can be active at a time
  - The module handles actual voice transmission
  - Call duration is limited (default 60 seconds in this example)
  - Timeouts protect the radio from stuck transmissions
*/
