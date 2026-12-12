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

void test_pinza_si_muove_poco_alla_volta() {
  StatoBraccio s = statoIniziale();  // parte chiusa
  aggiorna(s, 0, 0, PULS_D, 0.5f);   // apre per mezzo secondo
  float aperta = LIMITI[PINZA].avvio - VERSO[PINZA] * VEL_PINZA * 0.5f;
  TEST_ASSERT_FLOAT_WITHIN(0.01f, aperta, s.angolo[PINZA]);
  aggiorna(s, 0, 0, 0, 1.0f);  // rilasciato: resta dov'è
  TEST_ASSERT_FLOAT_WITHIN(0.01f, aperta, s.angolo[PINZA]);
  aggiorna(s, 0, 0, PULS_B, 0.2f);  // richiude un po'
  TEST_ASSERT_FLOAT_WITHIN(0.01f, aperta + VERSO[PINZA] * VEL_PINZA * 0.2f, s.angolo[PINZA]);
  for (int i = 0; i < 500; i++) aggiorna(s, 0, 0, PULS_D, 0.02f);  // tenuto a lungo
  TEST_ASSERT_EQUAL_FLOAT(LIMITI[PINZA].min, s.angolo[PINZA]);  // si ferma al limite
}

void test_click_tenuto_sposta_la_leva_sul_polso() {
  StatoBraccio s = statoIniziale();
  for (uint8_t i = 0; i < N_GIUNTI; i++) s.angolo[i] = POSA_LAVORO[i];
  aggiorna(s, 256, 300, PULS_K, 1.0f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 90 + VERSO[POLSO_ROT] * VEL_LEVA / 2, s.angolo[POLSO_ROT]);
  TEST_ASSERT_EQUAL_FLOAT(90, s.angolo[BASE]);    // base ferma
  TEST_ASSERT_EQUAL_FLOAT(90, s.angolo[SPALLA]);  // spalla ferma anche con leva inclinata in Y
  TEST_ASSERT_EQUAL_FLOAT(POSA_LAVORO[PINZA], s.angolo[PINZA]);  // il click non tocca più la pinza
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
  RUN_TEST(test_pinza_si_muove_poco_alla_volta);
  RUN_TEST(test_click_tenuto_sposta_la_leva_sul_polso);
  RUN_TEST(test_avvicina_arriva_senza_superare);
  return UNITY_END();
}
