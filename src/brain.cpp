#include "Arduino.h"
#include "screen.h"
#include "state_functions.h"

typedef enum { PRE_KICK_OFF, MAIN } MainGameState;

constexpr unsigned int BUZZERPIN = 11;
extern HardwareSerial Serial;

constexpr int COLPINS[] = {4, 5, 6};
constexpr int ROWPINS[] = {7, 8, 9, 10, 12};

// --- GAME STATE VARIABLES ---
static int col = 1, row = 2, goaliecol = 1; // Center kickoff defaults
static Player attacker = None;
static int P1Goals = 0, P2Goals = 0;
static unsigned long lastInputTime1 = 0, lastInputTime2 = 0;
static MainGameState matchstate = PRE_KICK_OFF;
unsigned long currentStrikerSpeed = 200;
unsigned long currentGkSpeed = 150;

// --- KICKOFF TIMING VARIABLES ---
constexpr int START_FREQ[] = {880, 880, 880, 1760};
constexpr int FREQ_DURATION[] = {200, 200, 200, 1000};
static bool StartSignal = true;
static int start_cnt = -1;
static unsigned long lastCntTime = 0;

// --- NEW MECHANICS TRACKING ---
static bool isContestedMidfield = true; 

// --- ABILITY RUNTIME STATUS ---
static bool sniperActive = false;
static bool slowMoActive = false;
static bool fogActive = false;
static unsigned long abilityStartTime = 0;
constexpr unsigned long ABILITY_DURATION = 3000; // 3 seconds window
unsigned long lastabilityP1 = 0, lastabilityP2 = 0;

// For Resetting LED
void reset() {
  for (int i = 0; i < 3; ++i) digitalWrite(COLPINS[i], LOW);
  for (int i = 0; i < 5; ++i) digitalWrite(ROWPINS[i], HIGH);
}

void goal_reset() {
  for (int i = 0; i < 3; ++i) digitalWrite(COLPINS[i], LOW);
  for (int i = 0; i < 5; ++i) digitalWrite(ROWPINS[i], HIGH);
  
  Serial.write(0xFE);
  Serial.write(0xAA);
  Serial.write(P1Goals);
  Serial.write(P2Goals);
  
  col = 1;
  row = 2;
  goaliecol = 1;
  isContestedMidfield = true;

  digitalWrite(COLPINS[col], HIGH);
  digitalWrite(ROWPINS[row], LOW);
}

// For Game Over
#ifdef IS_BRAIN
GameState game_over() {
  if (P1Goals == 3) {
    Serial.write(0x01);
  }
  if (P2Goals == 3) {
    Serial.write(0x02);
  }
  P1Goals = 0;
  P2Goals = 0;
  return MENU;
}
#endif

#ifdef IS_BRAIN
GameState gameloop() {
  reset();
  int p1_joyX = analogRead(A2), p1_joyY = analogRead(A3);
  int p2_joyX = analogRead(A0), p2_joyY = analogRead(A1);
  int buttonP1 = digitalRead(2), buttonP2 = digitalRead(3);
  switch (matchstate) {
  case PRE_KICK_OFF:
    if (StartSignal) {
      start_cnt = 0;
      tone(BUZZERPIN, START_FREQ[start_cnt], FREQ_DURATION[start_cnt]);
      lastCntTime = millis();
      StartSignal = false;
    }
    if (start_cnt >= 0) {
      if (millis() - lastCntTime >= 1000) {
        start_cnt++;
        lastCntTime = millis();

        if (start_cnt < 4){
          tone(BUZZERPIN, START_FREQ[start_cnt], FREQ_DURATION[start_cnt]);
        }
        else {
          start_cnt = -1;
          matchstate = MAIN;
          digitalWrite(COLPINS[col], HIGH);
          digitalWrite(ROWPINS[row], LOW);
        }
      }
    }
    break;
  case MAIN:
    unsigned long currTime = millis();
    // Turn off old LED
    digitalWrite(COLPINS[col], LOW);
    digitalWrite(ROWPINS[row], HIGH);

    if (sniperActive || slowMoActive || fogActive) {
      if (currTime - abilityStartTime >= ABILITY_DURATION) {
        sniperActive = false;
        slowMoActive = false;
        fogActive = false;
        tone(BUZZERPIN, 440, 250); // Power down hum
        delay(500);
      }
    }

    if (sniperActive) { currentStrikerSpeed = 80; }  // Blazing fast ball speed
    if (slowMoActive) { currentGkSpeed = 350; }     // Heavily lagged goalie movement

// ====================================================
    // MECHANIC 1: THE CONTESTED 50/50 MIDFIELD SPEED RACE
    // ====================================================
    if (isContestedMidfield && row == 2) {
      digitalWrite(COLPINS[1], HIGH);
      digitalWrite(ROWPINS[2], LOW);
      if (p1_joyX > 750 || p1_joyX < 325 || p1_joyY > 750 || p1_joyY < 300) {
        attacker = P1;
        isContestedMidfield = false;
        tone(BUZZERPIN, 880, 1000);
        delay(1500);
      } else if (p2_joyX > 750 || p2_joyX < 325 || p2_joyY > 750 || p2_joyY < 300) {
        attacker = P2;
        isContestedMidfield = false;
        tone(BUZZERPIN, 660, 1000);
        delay(1500);
      }
    }
    // P1 Action
    if (currTime - lastInputTime1 > currentStrikerSpeed && attacker == P1 && !isContestedMidfield) {
      bool moved = false;

      // Detect Input
      if (p1_joyY > 750 && col < 2) {
        col++;
        moved = true;

      } else if (p1_joyY < 300 && col > 0) {
        col--;
        moved = true;
      }
      
      if (p1_joyX > 750 && row < 4) {
        row++;
        moved = true;
      } else if (p1_joyX < 325 && row > 0) {
        row--;
        moved = true;
      } 
      // Moved Logic
      if (moved) {
        // Turn on new LED (Testing Phase)
        //digitalWrite(COLPINS[col], HIGH);
        //digitalWrite(ROWPINS[row], LOW);
        
        if (row == 4) {
          lastInputTime1 = currTime - 150;
        } else {
          lastInputTime1 = currTime;
        }
        delay(250);
      }
    } else if (currTime - lastInputTime1 > currentGkSpeed && attacker != P1 && !isContestedMidfield) {
      if (p1_joyY > 675 && goaliecol < 2) {
        goaliecol++;
        lastInputTime1 = currTime;
      } else if (p1_joyY < 350 && goaliecol > 0) {
        goaliecol--;
        lastInputTime1 = currTime;
      }
    }

    // P2 Logic 
    if (currTime - lastInputTime2 > currentStrikerSpeed && attacker == P2 && !isContestedMidfield) { 
      bool moved = false;

      // Detect Input
      if (p2_joyY < 300 && col < 2) {
        col++;
        moved = true;

      } else if (p2_joyY > 750 && col > 0) {
        col--;
        moved = true;
      }
      
      if (p2_joyX > 750 && row > 0) {
        row--;
        moved = true;
      } else if (p2_joyX < 325 && row < 4) {
        row++;
        moved = true;
      }
      // Moved Logic
      if (moved) {

        // Turn on new LED (Testing Phase)
        //digitalWrite(COLPINS[col], HIGH);
        //digitalWrite(ROWPINS[row], LOW);

        if (row == 0) {
          lastInputTime2 = currTime - 150;;
        } else {
          lastInputTime2 = currTime;
        }
        delay(250);
      }
      
    } else if (currTime - lastInputTime2 > currentGkSpeed && attacker != P2 && !isContestedMidfield) {
      if (p2_joyY > 675 && goaliecol > 0) {
        goaliecol--;
        lastInputTime2 = currTime;
      } else if (p2_joyY < 350 && goaliecol < 2) {
        goaliecol++;
        lastInputTime2 = currTime;
      }
    } 
    // Ability Activation
    if (attacker == P1 && millis() - lastabilityP1 >= 25000) {
      if (buttonP1 == LOW) {
        abilityStartTime = millis();
        switch (indexP1) {
          case 0:
            sniperActive = true;
            break;
          case 1:
            slowMoActive = true;
            break;
          case 2:
            fogActive = true;
            break;
        }
      }
    } else if (attacker == P2 && millis() - lastabilityP2 >= 25000) {
      if (buttonP2 == LOW) {
        abilityStartTime = millis();
        switch (indexP2) {
          case 0:
            sniperActive = true;
            break;
          case 1:
            slowMoActive = true;
            break;
          case 2:
            fogActive = true;
            break;
        }
      }
    }

    bool hideBall = false;

    if (fogActive) {
      // If fog is active, ONLY hide the ball if it enters the opponent's defensive rows
      if (attacker == P1 && row == 1) hideBall = true; // Hidden right before P2's goal line
      if (attacker == P2 && row == 3) hideBall = true; // Hidden right before P1's goal line
    } 

    // SINGLE CONDITIONAL BLOCK: Only light up the matrix if hideBall is false
    if (!hideBall) {
      digitalWrite(COLPINS[col], HIGH);
      digitalWrite(ROWPINS[row], LOW);
    }
    
    // ====================================================
    // MECHANIC 3: GOAL LINE COLLISION DETECTION
    // ====================================================
    if (row == 0) {
      if (goaliecol == col) {
        attacker = P1; row = 1; tone(BUZZERPIN, 1000, 150); delay(100);
      } else {
        P2Goals++; tone(BUZZERPIN, 300, 600); delay(600);
        if (P2Goals == 3) goal_reset(); return game_over();
        goal_reset(); matchstate = PRE_KICK_OFF; StartSignal = true;
        }
      } else if (row == 4) {
        if (goaliecol == col) {
          attacker = P2; row = 3; tone(BUZZERPIN, 1000, 150); delay(100);
        } else {
          P1Goals++; tone(BUZZERPIN, 1200, 600); delay(600);
          if (P1Goals == 3) goal_reset(); return game_over();
          goal_reset(); matchstate = PRE_KICK_OFF; StartSignal = true;
        }
      }
    break;
  }
  return MAIN_GAME;
}
#endif
