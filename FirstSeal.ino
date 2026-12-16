// The First Seal - a Wellspring legend (vertical slice)
// Arduboy FX / FX-C. Game logic lives in game.cpp; this file is the hardware layer.
#include <Arduboy2.h>
#include <ArduboyFX.h>
#include "fxdata/fxdata.h"
#include "platform.h"

Arduboy2Base arduboy;
BeepPin1 beep;
uint8_t *fb;

void fx_read(u24 addr, void *dst, uint16_t n) { FX::readDataBytes(addr, (uint8_t *)dst, n); }
uint8_t fx_byte(u24 addr) { uint8_t b; FX::readDataBytes(addr, &b, 1); return b; }
void save_write(const void *p, uint16_t n) { FX::saveGameState((const uint8_t *)p, n); }
uint8_t save_read(void *p, uint16_t n) { return FX::loadGameState((uint8_t *)p, n); }

void sfx(uint8_t id) {
  if (!arduboy.audio.enabled()) return;
  static const uint16_t freq[] PROGMEM = { 880, 1320, 220, 330, 160, 520, 990, 1760, 1180 };
  static const uint8_t dur[] PROGMEM = { 2, 4, 8, 4, 6, 12, 10, 18, 8 };
  beep.tone(beep.freq(pgm_read_word(&freq[id])), pgm_read_byte(&dur[id]));
}

void setup() {
  arduboy.begin();
  FX::begin(FX_DATA_PAGE, FX_SAVE_PAGE);
  arduboy.setFrameRate(60);
  beep.begin();
  fb = arduboy.getBuffer();
  game_init();
}

void loop() {
  if (!arduboy.nextFrame()) return;
  beep.timer();
  game_frame(arduboy.buttonsState());
  FX::display(CLEAR_BUFFER);
}
