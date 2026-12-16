#pragma once
// Platform layer: the same game code runs on the Arduboy FX-C and in a desktop test harness.
#include <stdint.h>
#include <string.h>

#ifdef ARDUINO
#include <avr/pgmspace.h>
typedef __uint24 u24;
#else
#define PROGMEM
#define PSTR(s) (s)
#define pgm_read_byte(p) (*(const uint8_t *)(p))
typedef uint32_t u24;
#endif

#define BTN_UP    0x80
#define BTN_RIGHT 0x40
#define BTN_LEFT  0x20
#define BTN_DOWN  0x10
#define BTN_A     0x08
#define BTN_B     0x04

extern uint8_t *fb;                                  // 128x64 frame buffer, vertical bytes
void fx_read(u24 addr, void *dst, uint16_t n);       // read from FX data area
uint8_t fx_byte(u24 addr);
void save_write(const void *p, uint16_t n);
uint8_t save_read(void *p, uint16_t n);              // 1 if a save was loaded
void sfx(uint8_t id);

enum { SFX_CURSOR, SFX_OK, SFX_DENY, SFX_HIT, SFX_HURT, SFX_ENC, SFX_HEAL, SFX_LEVEL, SFX_OPEN };

void game_init();
void game_frame(uint8_t buttons);
#ifndef ARDUINO
void game_debug(const char *cmd);
#endif
