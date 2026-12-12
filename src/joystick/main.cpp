// Firmware joystick: legge la Funduino JoyStick Shield V1.A e ne trasmette lo
// stato al braccio via WiFi (UDP). Sulla seriale mostra due righe, riscritte
// sul posto: stato attuale e ultimo pulsante premuto.
#include <Arduino.h>
#include <WiFiNINA.h>
#include <WiFiUdp.h>

#include "protocollo.h"
#include "secrets.h"

const uint8_t PIN_X = A0;
const uint8_t PIN_Y = A1;

// Pulsanti attivi bassi (premuto = LOW). K = click del joystick.
// Stesso ordine dei bit di `Pulsante` in protocollo.h.
const uint8_t BUTTON_PINS[] = {2, 3, 4, 5, 6, 7, 8};
const char BUTTON_NAMES[] = {'A', 'B', 'C', 'D', 'E', 'F', 'K'};

// Zona morta attorno al centro (letture entro ±SOGLIA = 0) e variazione
// minima di un asse per ridisegnare la seriale: filtra il rumore dell'ADC.
// Alza se a leva ferma il braccio deriva o la riga sfarfalla.
const int SOGLIA = 8;

// La seriale a 9600 baud è lenta: ridisegnare più spesso ritarderebbe l'invio.
const uint16_t PERIODO_SERIALE_MS = 150;
const uint16_t PERIODO_RICONNESSIONE_MS = 5000;

// Centro di ogni asse, misurato all'avvio: la leva deve essere ferma.
int centroX;
int centroY;

WiFiUDP udp;
const IPAddress ipBraccio(BRACCIO_IP);

// Ultimo stato mostrato sulla seriale.
int mostratoX = 10000;  // fuori scala: forza la prima stampa
int mostratoY = 10000;
uint8_t mostratiPulsanti = 0;
bool mostratoLink = false;
char mostratoUltimo = 0;

uint8_t pulsantiPrec = 0;
char ultimoPremuto = '-';

void setup() {
  Serial.begin(9600);
  Serial.println("BOOT");  // se compare più volte, la scheda si sta resettando
  for (uint8_t pin : BUTTON_PINS) pinMode(pin, INPUT_PULLUP);
  centroX = analogRead(PIN_X);
  centroY = analogRead(PIN_Y);

  if (WiFi.status() == WL_NO_MODULE) Serial.println("ERRORE: modulo WiFi non risponde");
  // Timeout 0: WiFi.begin() avvia la connessione e torna subito, senza
  // bloccare il loop. Lo stato si controlla poi con WiFi.status().
  WiFi.setTimeout(0);
  udp.begin(PORTA_UDP);
}

// Lettura centrata: 0 a riposo, circa da -512 a +511 a fondo corsa.
int leggiAsse(uint8_t pin, int centro) {
  int v = analogRead(pin) - centro;
  return abs(v) <= SOGLIA ? 0 : v;
}

// Riprova a collegarsi alla rete del braccio finché non c'è.
bool linkAttivo() {
  static unsigned long ultimoTentativo = -PERIODO_RICONNESSIONE_MS;
  static bool eraCollegato = false;
  bool collegato = WiFi.status() == WL_CONNECTED;
  // A ogni nuova connessione riapre la porta UDP: quella di prima non è più
  // valida se il modulo WiFi (nostro o del braccio) si è riavviato.
  if (collegato && !eraCollegato) {
    udp.stop();
    udp.begin(PORTA_UDP);
  }
  eraCollegato = collegato;
  if (collegato) return true;
  if (millis() - ultimoTentativo >= PERIODO_RICONNESSIONE_MS) {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    ultimoTentativo = millis();
  }
  return false;
}

void mostra(int x, int y, uint8_t pulsanti, bool link) {
  // Due righe riscritte sul posto: '\r' torna a inizio riga, ESC[A risale di
  // una riga. Larghezza fissa per coprire il testo vecchio.
  // Riga 1: stato attuale, la lettera sparisce al rilascio.
  char riga[32];
  snprintf(riga, sizeof(riga), "\rX=%5d Y=%5d premuti: ", x, y);
  Serial.print(riga);
  for (uint8_t i = 0; i < sizeof(BUTTON_PINS); i++) {
    Serial.print(pulsanti & (1 << i) ? BUTTON_NAMES[i] : ' ');
  }
  // Riga 2: resta anche dopo il rilascio.
  Serial.print("\r\nultimo pulsante premuto: ");
  Serial.print(ultimoPremuto);
  Serial.print(link ? "  WiFi: ok" : "  WiFi: --");
  Serial.print("\x1b[A");
}

void loop() {
  static unsigned long ultimoInvio = 0;
  static unsigned long ultimaStampa = 0;

  int x = leggiAsse(PIN_X, centroX);
  int y = leggiAsse(PIN_Y, centroY);
  uint8_t pulsanti = 0;  // un bit per pulsante premuto
  for (uint8_t i = 0; i < sizeof(BUTTON_PINS); i++) {
    if (digitalRead(BUTTON_PINS[i]) == LOW) pulsanti |= 1 << i;
  }
  // Pulsanti passati da rilasciato a premuto in questo giro.
  uint8_t nuovi = pulsanti & ~pulsantiPrec;
  for (uint8_t i = 0; i < sizeof(BUTTON_PINS); i++) {
    if (nuovi & (1 << i)) ultimoPremuto = BUTTON_NAMES[i];
  }
  pulsantiPrec = pulsanti;

  bool link = linkAttivo();

  // Invio a cadenza fissa anche a leva ferma: per il braccio è il segnale che
  // il joystick è vivo.
  if (link && millis() - ultimoInvio >= PERIODO_INVIO_MS) {
    ultimoInvio = millis();
    Pacchetto p = {MAGIC, (int16_t)x, (int16_t)y, pulsanti};
    udp.beginPacket(ipBraccio, PORTA_UDP);
    udp.write((const uint8_t *)&p, sizeof(p));
    udp.endPacket();
  }

  bool cambiato = abs(x - mostratoX) > SOGLIA || abs(y - mostratoY) > SOGLIA ||
                  pulsanti != mostratiPulsanti || link != mostratoLink ||
                  ultimoPremuto != mostratoUltimo;
  if (cambiato && millis() - ultimaStampa >= PERIODO_SERIALE_MS) {
    ultimaStampa = millis();
    mostratoX = x;
    mostratoY = y;
    mostratiPulsanti = pulsanti;
    mostratoLink = link;
    mostratoUltimo = ultimoPremuto;
    mostra(x, y, pulsanti, link);
  }
  delay(5);  // antirimbalzo pulsanti
}
