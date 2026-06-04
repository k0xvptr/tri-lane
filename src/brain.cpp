#include "Arduino.h"
#include "screen.h"
#include "state_functions.h"

typedef enum { PRE_KICK_OFF, MAIN } MainGameState;

constexpr unsigned int BUZZERPIN = 12;

extern HardwareSerial Serial;
constexpr int COLPINS[] = {4, 5, 6 };
constexpr int ROWPINS[] = {7, 8, 9, 10, 11};
static int col = 0, row = 0, goaliecol = 0;
static Player attacker = P1;
static int P1Goals = 0, P2Goals = 0;
static unsigned long lastInputTime1 = 0, lastInputTime2 = 0;
bool game_init = true;
MainGameState matchstate = PRE_KICK_OFF;
int CD_P1 = 0, CD_P2 = 0;
constexpr int START_FREQ[] = {880, 880, 880, 1760};
constexpr int FREQ_DURATION[] = {200, 200, 200, 1000};
static bool StartSignal = true;
static int start_cnt = -1;
static unsigned long lastCntTime = 0;

// Abilities
void sniper() {}

void slow() {}

void fog() {}

// For Resetting LED
void reset() {
  for (int i = 0; i < 3; ++i) digitalWrite(COLPINS[i], LOW);
  for (int i = 0; i < 5; ++i) digitalWrite(ROWPINS[i], HIGH);
}

// For Game Over
GameState game_over() {
  if (P1Goals == 3) {
  }
  if (P2Goals == 3) {
  }
  return MENU;
}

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

        if (start_cnt < 4)
          tone(BUZZERPIN, START_FREQ[start_cnt], FREQ_DURATION[start_cnt]);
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
    
    digitalWrite(COLPINS[col], LOW);
    digitalWrite(ROWPINS[row], HIGH);
    // P1 Action
    if (currTime - lastInputTime1 > 200 && attacker == P1) {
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
        // Turn off old LED 

        // Turn on new LED
        digitalWrite(COLPINS[col], HIGH);
        digitalWrite(ROWPINS[row], LOW);
        lastInputTime1 = currTime;
        delay(500);
      }
    } else if (currTime - lastInputTime1 > 150 && attacker != P1) {
      if (p1_joyY > 675 && goaliecol < 2) {
        goaliecol++;
        lastInputTime1 = currTime;
      } else if (p1_joyY < 350 && goaliecol > 0) {
        goaliecol--;
        lastInputTime1 = currTime;
      }
    }
    if (currTime - lastInputTime2 > 200 && attacker == P2) {
      digitalWrite(COLPINS[col], LOW);
      digitalWrite(ROWPINS[row], HIGH);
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
        // Turn off old LED

        // Turn on new LED
        digitalWrite(COLPINS[col], HIGH);
        digitalWrite(ROWPINS[row], LOW);
        delay(500);
        lastInputTime2 = currTime;
      }
      
    } else if (currTime - lastInputTime2 > 150 && attacker != P2) {
      if (p2_joyY > 675 && goaliecol > 0) {
        goaliecol--;
        lastInputTime2 = currTime;
      } else if (p2_joyY < 350 && goaliecol < 2) {
        goaliecol++;
        lastInputTime2 = currTime;
      }
    }
    break;
  }
  return MAIN_GAME;
}