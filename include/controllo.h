// Logica di controllo del braccio: dallo stato del joystick agli angoli dei
// giunti. Nessuna dipendenza da Arduino, così gira anche nei test sul PC.
//
// Controllo in velocità: leva e pulsanti dicono quanto veloce si muove un
// giunto, non dove deve andare. Rilasciando tutto il braccio resta fermo.
#pragma once
#include <stdint.h>

#include "protocollo.h"

enum Giunto : uint8_t { BASE, SPALLA, GOMITO, POLSO_VERT, POLSO_ROT, PINZA, N_GIUNTI };

struct Limiti {
  float min, max;
  float avvio;  // posa in cui Braccio.begin() lascia il servo
};

// Limiti meccanici e posa iniziale presi dalla libreria Braccio 2.0.4.
const Limiti LIMITI[N_GIUNTI] = {
    {0, 180, 0},     // BASE
    {15, 165, 40},   // SPALLA
    {0, 180, 180},   // GOMITO
    {0, 180, 170},   // POLSO_VERT
    {0, 180, 0},     // POLSO_ROT
    {10, 73, 73},    // PINZA: 10 aperta, 73 chiusa
};

// Posa in cui il braccio si porta da solo dopo l'avvio: dritto in verticale,
// ogni giunto a metà corsa così può muoversi in entrambi i versi.
const float POSA_LAVORO[N_GIUNTI] = {90, 90, 90, 90, 90, 73};

// --- Taratura: da regolare col braccio vero davanti ---
// Più alto = più rapido ma meno preciso nelle prese.
const float VEL_LEVA = 40;      // gradi/s a leva a fondo corsa
const float VEL_PULSANTI = 40;  // gradi/s tenendo premuto un pulsante
const float VEL_POSA = 20;      // gradi/s verso la posa di lavoro
// Metti -1 per invertire il verso di un giunto.
const float VERSO[N_GIUNTI] = {1, 1, 1, 1, 1, 1};

struct StatoBraccio {
  float angolo[N_GIUNTI];
  uint8_t pulsantiPrec;
};

inline StatoBraccio statoIniziale() {
  StatoBraccio s;
  for (uint8_t i = 0; i < N_GIUNTI; i++) s.angolo[i] = LIMITI[i].avvio;
  s.pulsantiPrec = 0;
  return s;
}

// Sposta ogni giunto verso `posa` di al più `vel * dt` gradi.
// Restituisce true finché almeno un giunto non è arrivato.
inline bool avvicina(StatoBraccio &s, const float posa[N_GIUNTI], float vel, float dt) {
  bool inMoto = false;
  float passo = vel * dt;
  for (uint8_t i = 0; i < N_GIUNTI; i++) {
    float diff = posa[i] - s.angolo[i];
    if (diff > passo) {
      s.angolo[i] += passo;
      inMoto = true;
    } else if (diff < -passo) {
      s.angolo[i] -= passo;
      inMoto = true;
    } else {
      s.angolo[i] = posa[i];  // ultimo passo: valore esatto, niente resti decimali
    }
  }
  return inMoto;
}

// +1 se è premuto solo `piu`, -1 se solo `meno`, 0 altrimenti.
inline float coppia(uint8_t pulsanti, uint8_t piu, uint8_t meno) {
  return (pulsanti & piu ? 1.0f : 0.0f) - (pulsanti & meno ? 1.0f : 0.0f);
}

// Avanza lo stato di `dt` secondi.
//   leva X  -> base            leva Y -> spalla
//   A / C   -> gomito          D / B  -> rotazione polso
//   E / F   -> polso verticale K      -> apre/chiude la pinza (a ogni pressione)
inline void aggiorna(StatoBraccio &s, int16_t x, int16_t y, uint8_t pulsanti, float dt) {
  float vel[N_GIUNTI] = {0};
  vel[BASE] = VEL_LEVA * x / 512.0f;
  vel[SPALLA] = VEL_LEVA * y / 512.0f;
  vel[GOMITO] = VEL_PULSANTI * coppia(pulsanti, PULS_A, PULS_C);
  vel[POLSO_ROT] = VEL_PULSANTI * coppia(pulsanti, PULS_B, PULS_D);
  vel[POLSO_VERT] = VEL_PULSANTI * coppia(pulsanti, PULS_E, PULS_F);

  for (uint8_t i = 0; i < N_GIUNTI; i++) {
    float a = s.angolo[i] + VERSO[i] * vel[i] * dt;
    if (a < LIMITI[i].min) a = LIMITI[i].min;
    if (a > LIMITI[i].max) a = LIMITI[i].max;
    s.angolo[i] = a;
  }

  // Pinza: cambia stato solo sul fronte di pressione di K, non mentre è tenuto.
  if (pulsanti & ~s.pulsantiPrec & PULS_K) {
    bool chiusa = s.angolo[PINZA] > (LIMITI[PINZA].min + LIMITI[PINZA].max) / 2;
    s.angolo[PINZA] = chiusa ? LIMITI[PINZA].min : LIMITI[PINZA].max;
  }
  s.pulsantiPrec = pulsanti;
}
