// Verifica della logica di controllo, sul PC: pio test -e native
#include <unity.h>

#include "controllo.h"

void setUp() {}
void tearDown() {}

void test_fermo_a_riposo() {
  StatoBraccio s = statoIniziale();
  aggiorna(s, 0, 0, 0, 1.0f);
  for (uint8_t i = 0; i < N_GIUNTI; i++) TEST_ASSERT_EQUAL_FLOAT(LIMITI[i].avvio, s.angolo[i]);
}

void test_leva_muove_base_in_proporzione() {
  StatoBraccio s = statoIniziale();
  aggiorna(s, 256, 0, 0, 1.0f);  // mezza leva per 1 s
  TEST_ASSERT_FLOAT_WITHIN(0.01f, LIMITI[BASE].avvio + VERSO[BASE] * VEL_LEVA / 2, s.angolo[BASE]);
  TEST_ASSERT_EQUAL_FLOAT(LIMITI[SPALLA].avvio, s.angolo[SPALLA]);
}

void test_non_supera_i_limiti() {
  StatoBraccio s = statoIniziale();
  for (int i = 0; i < 1000; i++) aggiorna(s, 511, 511, PULS_A | PULS_B | PULS_E, 0.02f);
  for (uint8_t i = 0; i < N_GIUNTI; i++) {
    TEST_ASSERT_TRUE(s.angolo[i] >= LIMITI[i].min && s.angolo[i] <= LIMITI[i].max);
  }
  TEST_ASSERT_EQUAL_FLOAT(LIMITI[SPALLA].max, s.angolo[SPALLA]);
  for (int i = 0; i < 1000; i++) aggiorna(s, -512, -512, PULS_C | PULS_D | PULS_F, 0.02f);
  TEST_ASSERT_EQUAL_FLOAT(LIMITI[SPALLA].min, s.angolo[SPALLA]);
  TEST_ASSERT_EQUAL_FLOAT(LIMITI[GOMITO].min, s.angolo[GOMITO]);
}

void test_pulsanti_opposti_si_annullano() {
  StatoBraccio s = statoIniziale();
  s.angolo[GOMITO] = 90;
  aggiorna(s, 0, 0, PULS_A | PULS_C, 1.0f);
  TEST_ASSERT_EQUAL_FLOAT(90, s.angolo[GOMITO]);
}

void test_pinza_cambia_solo_alla_pressione() {
  StatoBraccio s = statoIniziale();  // parte chiusa
  aggiorna(s, 0, 0, PULS_K, 0.02f);
  TEST_ASSERT_EQUAL_FLOAT(LIMITI[PINZA].min, s.angolo[PINZA]);  // aperta
  aggiorna(s, 0, 0, PULS_K, 0.02f);  // ancora tenuto: non cambia
  TEST_ASSERT_EQUAL_FLOAT(LIMITI[PINZA].min, s.angolo[PINZA]);
  aggiorna(s, 0, 0, 0, 0.02f);
  aggiorna(s, 0, 0, PULS_K, 0.02f);
  TEST_ASSERT_EQUAL_FLOAT(LIMITI[PINZA].max, s.angolo[PINZA]);  // richiusa
}

void test_avvicina_arriva_senza_superare() {
  StatoBraccio s = statoIniziale();
  int passi = 0;
  while (avvicina(s, POSA_LAVORO, 20, 0.02f)) {
    TEST_ASSERT_TRUE(++passi < 10000);
    for (uint8_t i = 0; i < N_GIUNTI; i++) {
      TEST_ASSERT_TRUE(s.angolo[i] >= LIMITI[i].min && s.angolo[i] <= LIMITI[i].max);
    }
  }
  for (uint8_t i = 0; i < N_GIUNTI; i++) TEST_ASSERT_EQUAL_FLOAT(POSA_LAVORO[i], s.angolo[i]);
  // Il giunto più lontano (base, 90 gradi) a 20 gradi/s impiega 4,5 s = 225 passi.
  TEST_ASSERT_INT_WITHIN(2, 225, passi);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_fermo_a_riposo);
  RUN_TEST(test_leva_muove_base_in_proporzione);
  RUN_TEST(test_non_supera_i_limiti);
  RUN_TEST(test_pulsanti_opposti_si_annullano);
  RUN_TEST(test_pinza_cambia_solo_alla_pressione);
  RUN_TEST(test_avvicina_arriva_senza_superare);
  return UNITY_END();
}
