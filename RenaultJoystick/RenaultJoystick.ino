#include <SPI.h>
#include <mcp_can.h>
#include <Keyboard.h>

#define CAN_CS 10
MCP_CAN CAN(CAN_CS);

uint32_t lastActionTime = 0;
const int buttonDebounce = 500; 
const int rotaryDebounce = 250; 

void setup() {
  if (CAN.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK) while(1);
  CAN.setMode(MCP_NORMAL);
  Keyboard.begin();
  Serial.begin(115200);
}

void loop() {
  uint32_t id;
  uint8_t len, data[8];

  // Wakeup signal (400ms, minimize USB-disturb)
  static uint32_t lastWake = 0;
  if (millis() - lastWake >= 400) {
    uint8_t wake[8] = {0x10, 0, 0, 0, 0, 0, 0, 0};
    CAN.sendMsgBuf(0x35D, 0, 8, wake);
    lastWake = millis();
  }

  if (CAN.checkReceive() == CAN_MSGAVAIL) {
    CAN.readMsgBuf(&id, &len, data);
    unsigned long now = millis();

    // --- JOYSTICK AND ROTATION (ID 0x63E) ---
    if (id == 0x63E && len == 2) {
      
      // DIRECTIONS (Use only tested and working a, c, e, i)
      if (data[0] != 0x00 && data[1] == 0x00) {
        if (now - lastActionTime > buttonDebounce) {
          char key = ' ';
          switch(data[0]) {
            case 0x10: key = 'a'; break; // Up
            case 0x20: key = 'c'; break; // Down
            case 0x30: key = 'e'; break; // Left
            case 0x40: key = 'i'; break; // Right
            case 0x01: key = 's'; break; // Enter 
          }
          if (key != ' ') {
            sendDirectKey(key);
            lastActionTime = now;
          }
        }
      }
      
      // Rotation (Use working u and z)
      if (data[0] == 0x00 && data[1] != 0x00) {
        if (now - lastActionTime > rotaryDebounce) {
          if (data[1] == 0x06) sendDirectKey('u'); // Right
          else if (data[1] == 0x05) sendDirectKey('z'); // Left
          lastActionTime = now;
        }
      }
    }

    // --- OTHER BUTTONS (ID 0x63D) ---
    // Will be sent as a double but it doesnt matter
    if (id == 0x63D && len == 1) {
      if (now - lastActionTime > buttonDebounce) {
        char key = ' ';
        switch(data[0]) {
          case 0x00: key = 'f'; break; // L-Left
          case 0x02: key = 'g'; break; // L-Right
          case 0x01: key = 'h'; break; // BACK
          case 0x08: key = 'j'; break; // MAP
          case 0x03: key = 'k'; break; // INFO
          case 0x04: key = 'l'; break; // MENU
          case 0x07: key = 'm'; break; // DEST
          case 0x06: key = 'n'; break; // REPEAT
          case 0x05: key = 'o'; break; // LIGHT
        }
        if (key != ' ') {
          sendDirectKey(key);
          lastActionTime = now;
        }
      }
    }
  }
}

void sendDirectKey(char c) {
  Keyboard.press(c);
  delay(35); // key press time
  Keyboard.releaseAll();
  
  // Clear the CAN bus
  while (CAN.checkReceive() == CAN_MSGAVAIL) {
    uint32_t dId; uint8_t dLen; uint8_t dData[8];
    CAN.readMsgBuf(&dId, &dLen, dData);
  }
}