// Protocollo joystick -> braccio, condiviso dai due firmware.
// Il joystick manda lo stato grezzo; è il braccio a decidere come muoversi.
#pragma once
#include <stdint.h>

// Il braccio fa da access point: con WiFiNINA prende sempre questo indirizzo.
#define BRACCIO_IP 192, 168, 4, 1
const uint16_t PORTA_UDP = 4210;

// Ogni quanto il joystick trasmette. Il braccio si ferma se non riceve
// nulla per TIMEOUT_LINK_MS (joystick spento o fuori portata).
const uint16_t PERIODO_INVIO_MS = 50;
const uint16_t TIMEOUT_LINK_MS = 300;

// Posizione di ogni pulsante nel campo `pulsanti` del pacchetto.
enum Pulsante : uint8_t {
  PULS_A = 1 << 0,  // giallo in alto
  PULS_B = 1 << 1,  // blu a destra
  PULS_C = 1 << 2,  // giallo in basso
  PULS_D = 1 << 3,  // blu a sinistra
  PULS_E = 1 << 4,
  PULS_F = 1 << 5,
  PULS_K = 1 << 6,  // click della leva
};

const uint8_t MAGIC = 0xB7;  // scarta pacchetti che non sono nostri

// Stessa architettura ai due capi, quindi stesso ordine dei byte: nessuna conversione.
struct __attribute__((packed)) Pacchetto {
  uint8_t magic;
  int16_t x;  // 0 a riposo, circa -512..+511
  int16_t y;
  uint8_t pulsanti;
};
