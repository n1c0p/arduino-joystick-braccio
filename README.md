# arduino-joystick-braccio

[Italiano](#italiano) · [English](#english)

---

## Italiano

Controllo senza fili di un braccio robotico **Tinkerkit Braccio** con una **joystick shield**, tramite WiFi diretto tra due **Arduino Uno WiFi Rev2**.

### Stato del progetto

| Parte | Stato |
|---|---|
| Lettura joystick (assi e pulsanti) | funziona |
| Collegamento WiFi tra le due schede | funziona |
| Angoli dei giunti calcolati dal braccio | funziona (verificato su seriale) |
| Movimento dei servo | **non ancora provato** |

### Hardware

- 2 × Arduino Uno WiFi Rev2
- Funduino JoyStick Shield V1.A (interruttore su **5V**)
- Tinkerkit Braccio con la sua shield e l'alimentatore 5 V 4 A

### Come funziona

La scheda del braccio crea una rete WiFi propria; il joystick si collega a quella, senza router. Il joystick invia il suo stato grezzo via UDP 20 volte al secondo; è il braccio a decidere come muoversi.

Il controllo è **in velocità**: leva e pulsanti dicono quanto veloce si muove un giunto, non dove deve andare. Rilasciando tutto, il braccio resta fermo. Se non arrivano pacchetti per 300 ms (joystick spento o fuori portata) il braccio si ferma.

| Comando | Giunto |
|---|---|
| Leva X | base |
| Leva Y | spalla |
| A / C | gomito |
| B / D | rotazione polso |
| E / F | polso verticale |
| K (click della leva) | apre/chiude la pinza |

### Struttura

| File | Contenuto |
|---|---|
| `src/joystick/main.cpp` | firmware joystick: legge la shield e trasmette |
| `src/braccio/main.cpp` | firmware braccio: access point, ricezione, servo |
| `include/protocollo.h` | formato del pacchetto, condiviso dai due firmware |
| `include/controllo.h` | dal joystick agli angoli dei giunti, limiti e taratura |
| `include/secrets.example.h` | modello per nome e password della rete WiFi |
| `test/test_controllo/` | test della logica di controllo, eseguiti sul PC |

### Preparazione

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

### Uso

```bash
pio run -e joystick -t upload     # carica il firmware joystick
pio run -e braccio -t upload      # carica il firmware braccio
pio device monitor -e joystick    # seriale del joystick
pio device monitor -e braccio     # seriale del braccio
pio test -e native                # test della logica sul PC
```

All'accensione la leva del joystick deve essere ferma: il centro viene misurato in quel momento. Il braccio impiega circa 9 secondi a creare la rete.

### Taratura

In `include/controllo.h`: `VEL_LEVA` e `VEL_PULSANTI` (velocità in gradi al secondo) e `VERSO` (metti `-1` per invertire un giunto). I valori attuali sono stime, da regolare col braccio vero.

### Note sulla Uno WiFi Rev2

- **Fuse BOOTEND.** PlatformIO non lo scrive per questa scheda, Arduino IDE sì. Senza, lo sketch si blocca al primo interrupt. `platformio.ini` lo imposta a ogni upload con `upload_flags = -Ufuse8:w:0x02:m`.
- **Seriale a 9600 baud.** A 115200 il ponte USB della scheda corrompe i dati.
- **Libreria Braccio.** Dichiara supporto solo per `avr`, `samd`, `sam`. Su questa scheda compila, ma l'uso reale coi servo resta da verificare.

---

## English

Wireless control of a **Tinkerkit Braccio** robot arm with a **joystick shield**, over a direct WiFi link between two **Arduino Uno WiFi Rev2** boards.

### Project status

| Part | Status |
|---|---|
| Joystick reading (axes and buttons) | working |
| WiFi link between the two boards | working |
| Joint angles computed on the arm side | working (checked on serial output) |
| Servo movement | **not tested yet** |

### Hardware

- 2 × Arduino Uno WiFi Rev2
- Funduino JoyStick Shield V1.A (switch set to **5V**)
- Tinkerkit Braccio with its own shield and 5 V 4 A power supply

### How it works

The arm board opens its own WiFi network and the joystick joins it, so no router is needed. The joystick sends its raw state over UDP 20 times a second; the arm decides how to move.

Control is **rate based**: the stick and buttons set how fast a joint moves, not where it goes. Release everything and the arm holds its position. If no packet arrives for 300 ms (joystick off or out of range) the arm stops.

| Input | Joint |
|---|---|
| Stick X | base |
| Stick Y | shoulder |
| A / C | elbow |
| B / D | wrist rotation |
| E / F | wrist pitch |
| K (stick click) | opens/closes the gripper |

### Layout

| File | Contents |
|---|---|
| `src/joystick/main.cpp` | joystick firmware: reads the shield and transmits |
| `src/braccio/main.cpp` | arm firmware: access point, receiver, servos |
| `include/protocollo.h` | packet format, shared by both firmwares |
| `include/controllo.h` | joystick state to joint angles, limits and tuning |
| `include/secrets.example.h` | template for the WiFi network name and password |
| `test/test_controllo/` | control logic tests, run on the PC |

Identifiers and comments in the source are in Italian.

### Setup

You need [PlatformIO](https://platformio.org/).

1. Copy `include/secrets.example.h` to `include/secrets.h` and pick a network name and password (at least 8 characters). The file is ignored by git.
2. In `platformio.ini`, replace the serial numbers in `upload_port` and `monitor_port` with those of your boards (`pio device list`). `upload_port` takes only the last 12 digits.
3. On Linux, give your user access to the board. This is needed once per PC.

   Without these steps the upload fails with `avrdude: usbdev_open(): cannot open device: Permission denied`: the Uno WiFi Rev2 is flashed through a built-in USB programmer (mEDBG, `03eb:2145`) that only root can access by default.

   1. Add your user to the `dialout` group:

      ```bash
      sudo usermod -aG dialout $USER
      ```

   2. **Log out and back in** (or reboot): the new group only applies from the next login. Then check that `dialout` is listed:

      ```bash
      groups
      ```

   3. Create the udev rule that hands the programmer to the `dialout` group:

      ```bash
      sudo tee /etc/udev/rules.d/99-arduino-medbg.rules <<'EOF'
      SUBSYSTEM=="usb", ATTRS{idVendor}=="03eb", ATTRS{idProduct}=="2145", MODE="0660", GROUP="dialout"
      EOF
      ```

   4. Reload the rules:

      ```bash
      sudo udevadm control --reload-rules
      ```

   5. **Unplug and replug the board's USB cable**: the rule only applies to a new connection.

   6. Check: the board must be listed and its port must belong to the `dialout` group.

      ```bash
      pio device list
      ls -l /dev/ttyACM*
      ```

      Expected: a `mEDBG CMSIS-DAP` line and permissions `crw-rw---- 1 root dialout`.

### Usage

```bash
pio run -e joystick -t upload     # flash the joystick firmware
pio run -e braccio -t upload      # flash the arm firmware
pio device monitor -e joystick    # joystick serial output
pio device monitor -e braccio     # arm serial output
pio test -e native                # control logic tests on the PC
```

Keep the stick still at power-up: its centre is measured at that moment. The arm takes about 9 seconds to bring its network up.

### Tuning

In `include/controllo.h`: `VEL_LEVA` and `VEL_PULSANTI` (speeds in degrees per second) and `VERSO` (set `-1` to reverse a joint). The current values are estimates, to be adjusted on the real arm.

### Uno WiFi Rev2 notes

- **BOOTEND fuse.** PlatformIO does not write it for this board, while the Arduino IDE does. Without it the sketch hangs on the first interrupt. `platformio.ini` sets it on every upload with `upload_flags = -Ufuse8:w:0x02:m`.
- **Serial at 9600 baud.** At 115200 the board's USB bridge corrupts data.
- **Braccio library.** It declares support for `avr`, `samd` and `sam` only. It compiles for this board, but real use with the servos is still to be verified.
