// Test Funduino JoyStick Shield V1.A: stato di assi e pulsanti più ultimo pulsante premuto, su due righe aggiornate solo quando cambiano.
#include <Arduino.h>

const uint8_t PIN_X = A0;
const uint8_t PIN_Y = A1;

// Pulsanti attivi bassi (premuto = LOW). K = click del joystick.
const uint8_t BUTTON_PINS[] = {2, 3, 4, 5, 6, 7, 8};
const char BUTTON_NAMES[] = {'A', 'B', 'C', 'D', 'E', 'F', 'K'};

// Variazione minima di un asse per stampare: filtra il rumore dell'ADC.
// Vale anche come zona morta attorno al centro (letture entro ±SOGLIA = 0).
// Alza se a leva ferma stampa ancora o non torna a 0, abbassa per più sensibilità.
const int SOGLIA = 8;

// Centro di ogni asse, misurato all'avvio: la leva deve essere ferma.
int centroX;
int centroY;

int lastX = 10000;  // fuori scala: forza la prima stampa
int lastY = 10000;
uint8_t lastButtons = 0;
char ultimoPremuto = '-';

void setup() {
  Serial.begin(9600);
  Serial.println("BOOT");  // se compare più volte, la scheda si sta resettando
  for (uint8_t pin : BUTTON_PINS) pinMode(pin, INPUT_PULLUP);
  centroX = analogRead(PIN_X);
  centroY = analogRead(PIN_Y);
}

// Lettura centrata: 0 a riposo, circa da -512 a +511 a fondo corsa.
int leggiAsse(uint8_t pin, int centro) {
  int v = analogRead(pin) - centro;
  return abs(v) <= SOGLIA ? 0 : v;
}

void loop() {
  int x = leggiAsse(PIN_X, centroX);
  int y = leggiAsse(PIN_Y, centroY);
  uint8_t buttons = 0;  // un bit per pulsante premuto
  for (uint8_t i = 0; i < sizeof(BUTTON_PINS); i++) {
    if (digitalRead(BUTTON_PINS[i]) == LOW) buttons |= 1 << i;
  }

  if (abs(x - lastX) > SOGLIA || abs(y - lastY) > SOGLIA || buttons != lastButtons) {
    lastX = x;
    lastY = y;
    // Pulsanti passati da rilasciato a premuto in questo giro.
    uint8_t nuovi = buttons & ~lastButtons;
    for (uint8_t i = 0; i < sizeof(BUTTON_PINS); i++) {
      if (nuovi & (1 << i)) ultimoPremuto = BUTTON_NAMES[i];
    }
    lastButtons = buttons;

    // Due righe riscritte sul posto: '\r' torna a inizio riga, ESC[A risale
    // di una riga. Larghezza fissa (numeri a 5 caratteri col segno, spazio per pulsante non
    // premuto) per coprire il testo vecchio.
    // Riga 1: stato attuale, la lettera sparisce al rilascio.
    char riga[32];
    snprintf(riga, sizeof(riga), "\rX=%5d Y=%5d premuti: ", x, y);
    Serial.print(riga);
    for (uint8_t i = 0; i < sizeof(BUTTON_PINS); i++) {
      Serial.print(buttons & (1 << i) ? BUTTON_NAMES[i] : ' ');
    }
    // Riga 2: resta anche dopo il rilascio.
    Serial.print("\r\nultimo pulsante premuto: ");
    Serial.print(ultimoPremuto);
    Serial.print("\x1b[A");
  }
  delay(20);  // antirimbalzo pulsanti e limite alla frequenza di stampa
}
