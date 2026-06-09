#include "../include/screen.h"
#include "state_functions.h"
#include "../.pio/libdeps/uno/LiquidCrystal/src/LiquidCrystal.h"

static LiquidCrystal localLCD(12, 11, 7, 8, 9, 10);
const Ability ABILITIES[] = {
    {"Sniper", "*Speed"}, {"SlowMo", "*input"}, {"Fog", "*blind" }
};
int indexP1 = 0, indexP2 = 0;
static bool P1Pressed = false, P2Pressed = false;
static unsigned long lastInputTimeP1 = 0, lastInputTimeP2 = 0;
static bool bootUpRefresh = true;

void screen_setup() {
  localLCD.begin(16, 2);
  localLCD.setCursor(7, 0);
  localLCD.print("|");
  localLCD.setCursor(7, 1);
  localLCD.print("|");
  const char *p1 = "P1";
  const char *p2 = "P2";
  localLCD.setCursor(3, 0);
  localLCD.print(p1);
  localLCD.setCursor(9, 0);
  localLCD.print(p2);
}

#ifdef IS_BRAIN
GameState selection_menu() {
  int p1_joyX = analogRead(A2);
  int p2_joyX = analogRead(A0);
  int p1_select = digitalRead(2);
  int p2_select = digitalRead(3);
  Serial.write(0xAA);
  Serial.write(highByte(p1_joyX));
  Serial.write(lowByte(p1_joyX));
  Serial.write(highByte(p2_joyX));
  Serial.write(lowByte(p2_joyX));
  Serial.write(p1_select == LOW ? 0 : 1);
  Serial.write(p2_select == LOW ? 0 : 1);

  if (Serial.available() > 0) {
    if (Serial.read() == 0xBB) {
      return MAIN_GAME;
    }
  }
  delay(15);
  return MENU;
}
#endif

#ifdef IS_DISPLAY
GameState selection_menu() {
  if (bootUpRefresh) {
    localLCD.setCursor(1, 0); localLCD.print(ABILITIES[indexP1].ability);
    localLCD.setCursor(1, 1); localLCD.print(ABILITIES[indexP1].desc);
    localLCD.setCursor(8, 0); localLCD.print(ABILITIES[indexP2].ability);
    localLCD.setCursor(8, 1); localLCD.print(ABILITIES[indexP2].desc);
    bootUpRefresh = false; // Turn it off so it doesn't freeze the screen
  }

  while (Serial.available() > 0 && Serial.peek() != 0xAA) {
    Serial.read();
  }
  int header = 0;
  int p1_joyX = 0, p2_joyX = 0;
  int p1_select = 0, p2_select = 0;
  if (Serial.available() >= 7) {
    header = Serial.read();
    if (header == 0xAA) {
      int highP1 = Serial.read();
      int lowP1 = Serial.read();
      p1_joyX = (highP1 << 8) | lowP1;
      int highP2 = Serial.read();
      int lowP2 = Serial.read();
      p2_joyX = (highP2 << 8) | lowP2;
      p1_select = Serial.read();
      p2_select = Serial.read(); 
    }
  } else {
    return MENU;
  }

  if (millis() - lastInputTimeP1 > 200) {
    bool inputDetectedP1 = false;

    // --- PLAYER 1 LOGIC ---
    if (!P1Pressed) {
      if (p1_joyX > 800) {
        indexP1++;
        inputDetectedP1 = true;
      } else if (p1_joyX < 300) {
        indexP1--;
        inputDetectedP1 = true;
      }

      if (indexP1 > 2)
        indexP1 = 0;
      if (indexP1 < 0)
        indexP1 = 2;

      if (inputDetectedP1) {
        localLCD.setCursor(1, 0);
        localLCD.print("      ");
        localLCD.setCursor(1, 1);
        localLCD.print("      ");
        localLCD.setCursor(1, 0);
        localLCD.print(ABILITIES[indexP1].ability);
        localLCD.setCursor(1, 1);
        localLCD.print(ABILITIES[indexP1].desc);
      }
    }
    
    if (inputDetectedP1) {
      lastInputTimeP1 = millis();
    }
  }
  
  if (millis() - lastInputTimeP2 > 200) {
    bool inputDetectedP2 = false;
    // --- PLAYER 2 LOGIC ---
    if (!P2Pressed) {
      if (p2_joyX > 800) {
        indexP2++;
        inputDetectedP2 = true;
      } else if (p2_joyX < 300) {
        indexP2--;
        inputDetectedP2 = true;
      }

      if (indexP2 > 2)
        indexP2 = 0;
      if (indexP2 < 0)
        indexP2 = 2;

      if (inputDetectedP2) {
        localLCD.setCursor(8, 0);
        localLCD.print("      ");
        localLCD.setCursor(8, 1);
        localLCD.print("      ");
        localLCD.setCursor(8, 0);
        localLCD.print(ABILITIES[indexP2].ability);
        localLCD.setCursor(8, 1);
        localLCD.print(ABILITIES[indexP2].desc);
      }
    }

    if (inputDetectedP2) {
      lastInputTimeP2 = millis();
    }
  }

  // --- SELECTION LOCK-IN REGISTRATION ---
  if (p1_select == 0 && !P1Pressed) {
    localLCD.setCursor(1, 0);
    localLCD.print("      ");
    localLCD.setCursor(1, 1);
    localLCD.print("      ");
    localLCD.setCursor(1, 0);
    localLCD.print("Ready!");
    P1Pressed = true;
  }

  if (p2_select == 0 && !P2Pressed) {
    localLCD.setCursor(8, 0);
    localLCD.print("      ");
    localLCD.setCursor(8, 1);
    localLCD.print("      ");
    localLCD.setCursor(8, 0);
    localLCD.print("Ready!");
    P2Pressed = true;
  }

  // Go Into Game After Players Chose Their Ability
  if (P1Pressed && P2Pressed) {
    localLCD.clear();

    // Serial.write(0xBB);

    delay(2000);
    return MAIN_GAME;
  }
  delay(15);
  return MENU;
}
#endif

#ifdef IS_DISPLAY

static unsigned long goalDisplayStartTime = 0;
static bool showingGoalMessage = false;
static int p1Score = 0;
static int p2Score = 0;

GameState gameloop() {
  unsigned long currTime = millis();

  // 1. CLEAR THE BUFFER UNTIL WE FIND A FRESH HEADER
  while (Serial.available() > 0 && Serial.peek() != 0xFE) {
    Serial.read(); // Throw away any background gameplay data bytes
  }

  // 2. A PACKET IS WAITING: Header(1) + Type(1) + P1(1) + P2(1) = 4 Bytes Minimum
  if (Serial.peek() == 0xFE && Serial.available() >= 4) {
    Serial.read(); // Burn the 0xFE header
    
    int messageType = Serial.read(); // Check the message type identifier
    
    if (messageType == 0xAA) {
      // VALID SCORE PACKET MATCHED! Safe to read data
      p1Score = Serial.read(); 
      p2Score = Serial.read(); 

      // Instantly trigger the clean visual layout
      localLCD.clear();
      localLCD.setCursor(5, 0);
      localLCD.print("GOAL!");
      
      goalDisplayStartTime = currTime;
      showingGoalMessage = true;
    } 
    else {
      // It was garbage or regular coordinate data! Flush it so it doesn't break anything
      Serial.read(); // Flush what would have been P1 byte
      Serial.read(); // Flush what would have been P2 byte
    }
  }

  // 3. DISPLAY TIMER (No Delays)
  if (showingGoalMessage) {
    if (currTime - goalDisplayStartTime >= 2500) {
      localLCD.clear();
      
      localLCD.setCursor(2, 0); 
      localLCD.print("SCORE: ");
      localLCD.print(p1Score);
      localLCD.print("-");
      localLCD.print(p2Score);
      
      showingGoalMessage = false; // Finished drawing, go back to idle wait
    }
  }

  return MAIN_GAME;
}
#endif

#ifdef IS_DISPLAY
GameState game_over() {
  while (Serial.peek() != 0x01 || Serial.peek() != 0x02) {
    Serial.read();
  }
  int winner = Serial.read();
  if (winner == 0x01) {
    localLCD.clear();
    localLCD.setCursor(1, 0);
    localLCD.print("Winner: P1"); 
  } else {
    localLCD.clear();
    localLCD.setCursor(1, 0);
    localLCD.print("Winner: P2");
  }
  delay(1000);
  localLCD.clear();
  return MENU;
}
#endif