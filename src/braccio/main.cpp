// Firmware braccio: crea una rete WiFi propria, riceve lo stato del joystick
// (UDP) e muove i servo del Tinkerkit Braccio. La logica che traduce il
// joystick in angoli sta in controllo.h.
#include <Arduino.h>
#include <Braccio.h>
#include <Servo.h>
#include <WiFiNINA.h>
#include <WiFiUdp.h>

#include "controllo.h"
#include "protocollo.h"
#include "secrets.h"

// La libreria Braccio vuole questi sei servo definiti nello sketch.
Servo base, shoulder, elbow, wrist_rot, wrist_ver, gripper;
Servo *const SERVO[N_GIUNTI] = {&base, &shoulder, &elbow, &wrist_ver, &wrist_rot, &gripper};

const uint16_t PERIODO_CONTROLLO_MS = 20;

WiFiUDP udp;
StatoBraccio stato = statoIniziale();
Pacchetto ultimo = {MAGIC, 0, 0, 0};
unsigned long ultimoRicevuto = 0;
bool maiRicevuto = true;

void setup() {
  Serial.begin(9600);
  Serial.println("BOOT");

  // Alimenta i servo gradualmente e li porta alla posa di avvio (circa 6 s).
  Braccio.begin();

  if (WiFi.status() == WL_NO_MODULE) Serial.println("ERRORE: modulo WiFi non risponde");
  if (WiFi.beginAP(WIFI_SSID, WIFI_PASSWORD) != WL_AP_LISTENING) {
    Serial.println("ERRORE: rete WiFi non creata");
  }
  udp.begin(PORTA_UDP);
  Serial.print("Rete pronta: ");
  Serial.println(WIFI_SSID);
}

// Angoli comandati su una riga riscritta sul posto, solo quando cambiano:
// permette di provare il collegamento anche senza servo alimentati.
void mostra(const int gradi[N_GIUNTI]) {
  static int mostrati[N_GIUNTI];
  static unsigned long ultimaStampa = 0;
  if (memcmp(gradi, mostrati, sizeof(mostrati)) == 0) return;
  if (millis() - ultimaStampa < 200) return;  // seriale lenta: non rallentare il controllo
  ultimaStampa = millis();
  memcpy(mostrati, gradi, sizeof(mostrati));
  char riga[64];
  snprintf(riga, sizeof(riga), "\rbase=%3d spalla=%3d gomito=%3d polsoV=%3d polsoR=%3d pinza=%2d",
           gradi[BASE], gradi[SPALLA], gradi[GOMITO], gradi[POLSO_VERT], gradi[POLSO_ROT], gradi[PINZA]);
  Serial.print(riga);
}

void loop() {
  static unsigned long ultimoTick = 0;
  static bool linkPrec = false;

  // Svuota la coda e tiene solo il pacchetto più recente.
  while (udp.parsePacket() > 0) {
    Pacchetto p;
    if (udp.read((uint8_t *)&p, sizeof(p)) == sizeof(p) && p.magic == MAGIC) {
      ultimo = p;
      ultimoRicevuto = millis();
      maiRicevuto = false;
    }
  }

  unsigned long ora = millis();
  if (ora - ultimoTick < PERIODO_CONTROLLO_MS) return;
  float dt = (ora - ultimoTick) / 1000.0f;
  ultimoTick = ora;

  // Sicurezza: senza pacchetti recenti il braccio resta fermo dov'è.
  bool link = !maiRicevuto && ora - ultimoRicevuto < TIMEOUT_LINK_MS;
  if (link != linkPrec) Serial.println(link ? "\njoystick collegato" : "\njoystick perso");
  linkPrec = link;

  if (link) {
    aggiorna(stato, ultimo.x, ultimo.y, ultimo.pulsanti, dt);
  } else {
    aggiorna(stato, 0, 0, 0, dt);
  }
  int gradi[N_GIUNTI];
  for (uint8_t i = 0; i < N_GIUNTI; i++) {
    gradi[i] = (int)(stato.angolo[i] + 0.5f);
    SERVO[i]->write(gradi[i]);
  }
  mostra(gradi);
}
