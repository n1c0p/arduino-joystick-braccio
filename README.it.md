# arduino-joystick-braccio

[English](README.md) · **Italiano**

Controllo senza fili di un braccio robotico **Tinkerkit Braccio** con una **joystick shield**, tramite WiFi diretto tra due **Arduino Uno WiFi Rev2**.

## Stato del progetto

| Parte | Stato |
|---|---|
| Lettura joystick (assi e pulsanti) | funziona |
| Collegamento WiFi tra le due schede | funziona |
| Angoli dei giunti calcolati dal braccio | funziona (verificato su seriale) |
| Movimento dei servo | funziona (presa e spostamento di un piccolo oggetto) |

## Hardware

- 2 × Arduino Uno WiFi Rev2
- Funduino JoyStick Shield V1.A (interruttore su **5V**)
- Tinkerkit Braccio con la sua shield e l'alimentatore 5 V 4 A

## Come funziona

La scheda del braccio crea una rete WiFi propria; il joystick si collega a quella, senza router. Il joystick invia il suo stato grezzo via UDP 20 volte al secondo; è il braccio a decidere come muoversi.

Il controllo è **in velocità**: leva e pulsanti dicono quanto veloce si muove un giunto, non dove deve andare. Rilasciando tutto, il braccio resta fermo. Se non arrivano pacchetti per 300 ms (joystick spento o fuori portata) il braccio si ferma.

| Comando | Giunto |
|---|---|
| Leva X | base |
| Leva Y | spalla |
| A / C | gomito |
| B / D | pinza: chiude / apre, poco alla volta |
| E / F | polso verticale |
| K tenuto premuto + leva X | rotazione polso |

K è il click della leva. Mentre è premuto base e spalla restano ferme, anche se la leva si inclina. La pinza si muove solo finché tieni premuto B o D e si ferma dove rilasci.

## Struttura

| File | Contenuto |
|---|---|
| `src/joystick/main.cpp` | firmware joystick: legge la shield e trasmette |
| `src/braccio/main.cpp` | firmware braccio: access point, ricezione, servo |
| `include/protocollo.h` | formato del pacchetto, condiviso dai due firmware |
| `include/controllo.h` | dal joystick agli angoli dei giunti, limiti e taratura |
| `include/secrets.example.h` | modello per nome e password della rete WiFi |
| `test/test_controllo/` | test della logica di controllo, eseguiti sul PC |

## Preparazione

Serve [PlatformIO](https://platformio.org/).

1. Copia `include/secrets.example.h` in `include/secrets.h` e scegli nome e password della rete (almeno 8 caratteri). Il file è escluso da git.
2. In `platformio.ini` sostituisci i numeri di serie in `upload_port` e `monitor_port` con quelli delle tue schede (`pio device list`). Per `upload_port` valgono solo le ultime 12 cifre.
3. Su Linux, dai al tuo utente l'accesso alla scheda. Va fatto una volta sola per PC.

   Senza questi passaggi l'upload fallisce con `avrdude: usbdev_open(): cannot open device: Permission denied`: la Uno WiFi Rev2 si programma tramite un programmatore USB integrato (mEDBG, `03eb:2145`) che di default è accessibile solo a root.

   1. Aggiungi il tuo utente al gruppo `dialout`:

      ```bash
      sudo usermod -aG dialout $USER
      ```

   2. **Esci dalla sessione e rientra** (o riavvia): il nuovo gruppo vale solo dal login successivo. Poi controlla che `dialout` compaia nell'elenco:

      ```bash
      groups
      ```

   3. Crea la regola udev che assegna il programmatore al gruppo `dialout`:

      ```bash
      sudo tee /etc/udev/rules.d/99-arduino-medbg.rules <<'EOF'
      SUBSYSTEM=="usb", ATTRS{idVendor}=="03eb", ATTRS{idProduct}=="2145", MODE="0660", GROUP="dialout"
      EOF
      ```

   4. Ricarica le regole:

      ```bash
      sudo udevadm control --reload-rules
      ```

   5. **Scollega e ricollega il cavo USB** della scheda: la regola si applica solo a un nuovo collegamento.

   6. Verifica: la scheda deve comparire e la porta deve appartenere al gruppo `dialout`.

      ```bash
      pio device list
      ls -l /dev/ttyACM*
      ```

      Atteso: una riga `mEDBG CMSIS-DAP` e permessi `crw-rw---- 1 root dialout`.

## Uso

```bash
pio run -e joystick -t upload     # carica il firmware joystick
pio run -e braccio -t upload      # carica il firmware braccio
pio device monitor -e joystick    # seriale del joystick
pio device monitor -e braccio     # seriale del braccio
pio test -e native                # test della logica sul PC
```

All'accensione la leva del joystick deve essere ferma: il centro viene misurato in quel momento.

Dai corrente al braccio dall'alimentatore 5 V della shield **prima** che la scheda parta (oppure riavvia la scheda dopo): i servo vengono alimentati gradualmente solo all'avvio. Il braccio va prima nella posa di avvio della libreria Braccio, poi sale piano in una posa di lavoro, dritto in verticale con ogni giunto a metà corsa, e crea la rete. L'intera sequenza dura circa 15 secondi. La shield alimenta anche Arduino, quindi il braccio funziona senza USB.

Se il collegamento WiFi cade, le due schede si riprendono da sole: il braccio ricrea la rete e il joystick si ricollega.

## Taratura

In `include/controllo.h`: `VEL_LEVA`, `VEL_PULSANTI` e `VEL_PINZA` (velocità in gradi al secondo) e `VERSO` (metti `-1` per invertire un giunto). `POSA_LAVORO` è la posa in cui il braccio si porta dopo l'avvio e `VEL_POSA` la velocità con cui ci arriva.

Valori attuali: leva e pulsanti 40 gradi/s, pinza 30 gradi/s, salita alla posa di lavoro 20 gradi/s.

## Note sulla Uno WiFi Rev2

- **Fuse BOOTEND.** PlatformIO non lo scrive per questa scheda, Arduino IDE sì. Senza, lo sketch si blocca al primo interrupt. `platformio.ini` lo imposta a ogni upload con `upload_flags = -Ufuse8:w:0x02:m`.
- **Seriale a 9600 baud.** A 115200 il ponte USB della scheda corrompe i dati.
- **Libreria Braccio.** Dichiara supporto solo per `avr`, `samd`, `sam`. Su questa scheda compila e funziona comunque, accensione graduale compresa.
