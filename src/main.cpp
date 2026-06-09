#include "../include/state_functions.h"

#ifdef IS_DISPLAY
#include "screen.h"
#endif

#ifdef IS_BRAIN
constexpr unsigned int P2_JOYSTICKBUTTON = 3;
constexpr unsigned int P1_JOYSTICKBUTTON = 2;
#endif

// Initialize Variables
extern HardwareSerial Serial;
typedef GameState (*state_funcs)();

GameState game_state = MENU;
static constexpr state_funcs functions[] = {
  selection_menu, gameloop, game_over 
};

void setup() {
  Serial.begin(115200);
  #ifdef IS_DISPLAY
  screen_setup();
  #endif
  
  #ifdef IS_BRAIN
  for (int pin = 4; pin < 14; ++pin) {
    pinMode(pin, OUTPUT);
  }
  for (int col = 4; col < 7; ++col) {
    digitalWrite(col, LOW);
  }
  for (int row = 7; row < 12; ++row){
    digitalWrite(row, HIGH);
  }
  pinMode(P1_JOYSTICKBUTTON, INPUT_PULLUP);
  pinMode(P2_JOYSTICKBUTTON, INPUT_PULLUP);
  #endif
}

void loop() {
  game_state = functions[game_state]();
  _delay_ms(15);
}

