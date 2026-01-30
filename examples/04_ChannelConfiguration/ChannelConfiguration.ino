/*
  DMR828S Channel Configuration Example
  
  This example demonstrates:
  - Setting channels (1-16)
  - Configuring frequencies
  - Setting color codes and time slots
  - Bandwidth configuration
  - CTCSS tones
  - SQL (squelch) settings
  - Getting current channel parameters
*/

#include "DMR828S.h"

DMR828S dmr(Serial2);

// Example frequency definitions (in Hz)
#define FREQ_VHF_LOW    135000000   // 135 MHz
#define FREQ_VHF_HIGH   174000000   // 174 MHz
#define FREQ_UHF_LOW    400000000   // 400 MHz
#define FREQ_UHF_HIGH   500000000   // 500 MHz
#define FREQ_446        446000000   // 446 MHz (common)
#define FREQ_462        462000000   // 462 MHz (GMRS)

void setup() {
  Serial.begin(115200);
  Serial.println("\n\nDMR828S Channel Configuration Example");
  Serial.println("=====================================\n");
  
  // Initialize DMR module
  dmr.begin(57600);
  dmr.enableDebug(false);
  
  // Basic configuration
  dmr.setRadioID(0x000001);
  dmr.setChannel(1);
  dmr.setVolume(5);
  
  // Set up channel configuration
  configureChannels();
  
  printMenu();
  
  Serial.println("\nChannel configuration ready!");
}

void loop() {
  dmr.update();
  
  if (Serial.available()) {
    handleCommand();
  }
  
  delay(50);
}

/*
  CONFIGURE MULTIPLE CHANNELS WITH DIFFERENT SETTINGS
*/
void configureChannels() {
  Serial.println("Configuring channels...\n");
  
  // Channel 1: 446.0 MHz - Analog mode
  Serial.println("Channel 1: 446.0 MHz (DMR)");
  dmr.setChannel(1);
  dmr.setFrequency(FREQ_446, FREQ_446);
  dmr.setColorCode(1);
  dmr.setTimeSlot(1);
  dmr.setBandwidth(12500); // 12.5 kHz
  dmr.setSQLLevel(3);
  
  // Channel 2: 446.025 MHz - Analog mode
  Serial.println("Channel 2: 446.025 MHz (DMR)");
  dmr.setChannel(2);
  dmr.setFrequency(446025000, 446025000);
  dmr.setColorCode(1);
  dmr.setTimeSlot(2);
  dmr.setBandwidth(12500);
  dmr.setSQLLevel(3);
  
  // Channel 3: 462.0 MHz - GMRS frequency
  Serial.println("Channel 3: 462.0 MHz (GMRS)");
  dmr.setChannel(3);
  dmr.setFrequency(FREQ_462, FREQ_462);
  dmr.setColorCode(1);
  dmr.setTimeSlot(1);
  dmr.setBandwidth(12500);
  dmr.setSQLLevel(2);
  
  Serial.println("\nChannels configured successfully!\n");
}

/*
  SET FREQUENCY FOR CURRENT CHANNEL
  Frequencies are in Hz
*/
void setChannelFrequency(uint32_t rxFreq, uint32_t txFreq) {
  Serial.println("\nSetting frequency...");
  Serial.println("RX: " + String(rxFreq / 1000000.0, 3) + " MHz");
  Serial.println("TX: " + String(txFreq / 1000000.0, 3) + " MHz");
  
  dmr.setFrequency(rxFreq, txFreq);
  
  Serial.println("Frequency set!");
}

/*
  SWITCH TO A DIFFERENT CHANNEL
*/
void switchChannel(uint8_t channelNum) {
  if (channelNum < 1 || channelNum > 16) {
    Serial.println("Error: Channel must be between 1 and 16");
    return;
  }
  
  Serial.println("\nSwitching to Channel " + String(channelNum) + "...");
  dmr.setChannel(channelNum);
  
  // Display new channel parameters
  displayCurrentChannelInfo();
}

/*
  DISPLAY CURRENT CHANNEL INFORMATION
*/
void displayCurrentChannelInfo() {
  Serial.println("\n--- Current Channel Info ---");
  
  // Get channel parameters
  DMRChannelParams params;
  if (dmr.getCurrentChannelParams(params)) {
    Serial.println("RX Frequency: " + String(params.rxFreq / 1000000.0, 3) + " MHz");
    Serial.println("TX Frequency: " + String(params.txFreq / 1000000.0, 3) + " MHz");
    Serial.println("TX Power: " + String(params.power) + " W");
    Serial.println("Color Code: " + String(params.colorCode));
    Serial.println("Time Slot: " + String(params.timeSlot));
    Serial.println("Bandwidth: " + String(params.bandwidth) + " Hz");
    Serial.println("SQL Level: " + String(params.sqlLevel));
  } else {
    Serial.println("Could not retrieve channel parameters");
  }
  
  Serial.println("");
}

/*
  CONFIGURE CTCSS TONE (Continuous Tone-Coded Squelch System)
  Used for analog-mode squelch control
*/
void configureCTCSS(uint8_t ctcssCode) {
  Serial.println("\nConfiguring CTCSS...");
  Serial.println("CTCSS Code: " + String(ctcssCode));
  
  // Set CTCSS type (0=Off, 1=Encode, 2=Decode, 3=Encode+Decode)
  dmr.setCTCSSType(1); // Encode
  
  // Set CTCSS code
  dmr.setCTCSSCode(ctcssCode);
  
  Serial.println("CTCSS configured!");
}

/*
  SET TRANSMIT POWER
  Power levels typically: 1=1W, 2=2.5W, 3=5W, 4=10W (varies by hardware)
*/
void setTXPower(uint8_t powerLevel) {
  Serial.println("\nSetting TX Power...");
  Serial.println("Power Level: " + String(powerLevel));
  
  dmr.setTXPower(powerLevel);
  
  Serial.println("TX Power set!");
}

/*
  SET BANDWIDTH
  12500 = 12.5 kHz (narrow)
  25000 = 25 kHz (wide)
*/
void setBandwidth(uint16_t bwHz) {
  String bwStr = (bwHz == 12500) ? "12.5 kHz" : 
                 (bwHz == 25000) ? "25 kHz" : 
                 String(bwHz) + " Hz";
  
  Serial.println("\nSetting Bandwidth to: " + bwStr);
  dmr.setBandwidth(bwHz);
  
  Serial.println("Bandwidth set!");
}

/*
  SET SQUELCH LEVEL (SQL)
  0-9, higher = more squelch (ignore weaker signals)
*/
void setSquelchLevel(uint8_t sqlLevel) {
  if (sqlLevel > 9) {
    Serial.println("Error: SQL level must be 0-9");
    return;
  }
  
  Serial.println("\nSetting Squelch Level to: " + String(sqlLevel));
  dmr.setSQLLevel(sqlLevel);
  
  Serial.println("Squelch level set!");
}

/*
  PRINT PRESET FREQUENCIES
*/
void printFrequencies() {
  Serial.println("\n--- Preset Frequencies ---");
  Serial.println("VHF Low:  135 MHz (FREQ_VHF_LOW)");
  Serial.println("VHF High: 174 MHz (FREQ_VHF_HIGH)");
  Serial.println("UHF Low:  400 MHz (FREQ_UHF_LOW)");
  Serial.println("UHF High: 500 MHz (FREQ_UHF_HIGH)");
  Serial.println("446 MHz:  446 MHz (Common)");
  Serial.println("462 MHz:  462 MHz (GMRS)");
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
  
  // Single character commands
  if (input.length() == 1) {
    switch(input[0]) {
      case 'h':
        printMenu();
        break;
      case 'i':
        displayCurrentChannelInfo();
        break;
      case 'f':
        printFrequencies();
        break;
      default:
        Serial.println("Unknown command. Type 'h' for help.");
    }
    return;
  }
  
  // Multi-character commands
  if (input.startsWith("ch ")) {
    uint8_t ch = input.substring(3).toInt();
    switchChannel(ch);
  }
  else if (input.startsWith("freq ")) {
    parseFrequencyCommand(input.substring(5));
  }
  else if (input.startsWith("power ")) {
    uint8_t power = input.substring(6).toInt();
    setTXPower(power);
  }
  else if (input.startsWith("bw ")) {
    uint16_t bw = input.substring(3).toInt();
    setBandwidth(bw);
  }
  else if (input.startsWith("sql ")) {
    uint8_t sql = input.substring(4).toInt();
    setSquelchLevel(sql);
  }
  else {
    Serial.println("Unknown command. Type 'h' for help.");
  }
}

/*
  PARSE FREQUENCY COMMAND
  Format: freq <mhz> or freq <rx_mhz> <tx_mhz>
*/
void parseFrequencyCommand(const String &input) {
  int spacePos = input.indexOf(' ');
  
  if (spacePos == -1) {
    // Single frequency (use same for RX and TX)
    float mhz = input.toFloat();
    uint32_t hz = (uint32_t)(mhz * 1000000);
    setChannelFrequency(hz, hz);
  } else {
    // Separate RX and TX frequencies
    float rxMhz = input.substring(0, spacePos).toFloat();
    float txMhz = input.substring(spacePos + 1).toFloat();
    uint32_t rxHz = (uint32_t)(rxMhz * 1000000);
    uint32_t txHz = (uint32_t)(txMhz * 1000000);
    setChannelFrequency(rxHz, txHz);
  }
}

/*
  PRINT COMMAND MENU
*/
void printMenu() {
  Serial.println("\n===== CHANNEL CONFIGURATION MENU =====");
  Serial.println("ch <num>        - Switch to channel (1-16)");
  Serial.println("                  Example: ch 5");
  Serial.println("");
  Serial.println("freq <mhz>      - Set frequency");
  Serial.println("                  Example: freq 446.0");
  Serial.println("");
  Serial.println("freq <rx> <tx>  - Set RX and TX frequencies");
  Serial.println("                  Example: freq 446.0 446.025");
  Serial.println("");
  Serial.println("power <1-4>     - Set TX power level");
  Serial.println("                  Example: power 3");
  Serial.println("");
  Serial.println("bw <size>       - Set bandwidth");
  Serial.println("                  Options: 12500 (12.5 kHz) or 25000 (25 kHz)");
  Serial.println("");
  Serial.println("sql <0-9>       - Set squelch level");
  Serial.println("                  Higher = more squelch");
  Serial.println("");
  Serial.println("i               - Show current channel info");
  Serial.println("f               - Show preset frequencies");
  Serial.println("h               - Show this help menu");
  Serial.println("========================================\n");
}

/*
  FREQUENCY NOTES:
  
  Common Frequency Ranges:
  - VHF: 135-174 MHz (aviation, marine, amateur)
  - UHF: 400-500 MHz (professional, amateur)
  - 446 MHz: European PMR446 standard
  - 462 MHz: US GMRS frequencies
  
  BANDWIDTH:
  - 12.5 kHz: Narrow (better for digital, longer range)
  - 25 kHz: Wide (better audio quality)
  
  COLOR CODE (0-15):
  - Used in DMR to separate talk groups
  - All radios in a group must have same color code
  - Common values: 1, 2, 3
  
  TIME SLOT (1-2):
  - DMR uses 2 time slots per frequency
  - Allows 2 simultaneous conversations
  - Must match your talk group configuration
  
  SQUELCH (SQL):
  - Prevents noise when no signal
  - 0 = Off (always hear)
  - 9 = Maximum (only strong signals)
  - Typical: 2-4 for good balance
*/
