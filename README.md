# arduino-joystick-braccio

**English** · [Italiano](README.it.md)

Wireless control of a **Tinkerkit Braccio** robot arm with a **joystick shield**, over a direct WiFi link between two **Arduino Uno WiFi Rev2** boards.

## Project status

| Part | Status |
|---|---|
| Joystick reading (axes and buttons) | working |
| WiFi link between the two boards | working |
| Joint angles computed on the arm side | working (checked on serial output) |
| Servo movement | working (pick and place of a small object) |

## Hardware

- 2 × Arduino Uno WiFi Rev2
- Funduino JoyStick Shield V1.A (switch set to **5V**)
- Tinkerkit Braccio with its own shield and 5 V 4 A power supply

## How it works

The arm board opens its own WiFi network and the joystick joins it, so no router is needed. The joystick sends its raw state over UDP 20 times a second; the arm decides how to move.

Control is **rate based**: the stick and buttons set how fast a joint moves, not where it goes. Release everything and the arm holds its position. If no packet arrives for 300 ms (joystick off or out of range) the arm stops.

| Input | Joint |
|---|---|
| Stick X | base |
| Stick Y | shoulder |
| A / C | elbow |
| B / D | gripper: close / open, a little at a time |
| E / F | wrist pitch |
| K held down + stick X | wrist rotation |

K is the stick click. While it is held the base and shoulder stay still, even if the stick tilts. The gripper moves only while B or D is held and stops where you release it.

## Layout

| File | Contents |
|---|---|
| `src/joystick/main.cpp` | joystick firmware: reads the shield and transmits |
| `src/braccio/main.cpp` | arm firmware: access point, receiver, servos |
| `include/protocollo.h` | packet format, shared by both firmwares |
| `include/controllo.h` | joystick state to joint angles, limits and tuning |
| `include/secrets.example.h` | template for the WiFi network name and password |
| `test/test_controllo/` | control logic tests, run on the PC |

Identifiers and comments in the source are in Italian.

## Setup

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

## Usage

```bash
pio run -e joystick -t upload     # flash the joystick firmware
pio run -e braccio -t upload      # flash the arm firmware
pio device monitor -e joystick    # joystick serial output
pio device monitor -e braccio     # arm serial output
pio test -e native                # control logic tests on the PC
```

Keep the stick still at power-up: its centre is measured at that moment.

Power the arm from the shield's 5 V supply **before** the board starts (or reset the board afterwards): the servos are ramped up gently only at start-up. The arm first goes to the Braccio start pose, then rises slowly to a working pose, upright with every joint at mid travel, and brings its network up. The whole sequence takes about 15 seconds. The shield also powers the Arduino, so the arm runs without USB.

If the WiFi link drops, both boards recover on their own: the arm recreates its network and the joystick reconnects.

## Tuning

In `include/controllo.h`: `VEL_LEVA`, `VEL_PULSANTI` and `VEL_PINZA` (speeds in degrees per second) and `VERSO` (set `-1` to reverse a joint). `POSA_LAVORO` is the pose the arm moves to after start-up and `VEL_POSA` the speed it gets there.

Current values: stick and buttons 40 deg/s, gripper 30 deg/s, rise to the work pose 20 deg/s.

## Uno WiFi Rev2 notes

- **BOOTEND fuse.** PlatformIO does not write it for this board, while the Arduino IDE does. Without it the sketch hangs on the first interrupt. `platformio.ini` sets it on every upload with `upload_flags = -Ufuse8:w:0x02:m`.
- **Serial at 9600 baud.** At 115200 the board's USB bridge corrupts data.
- **Braccio library.** It declares support for `avr`, `samd` and `sam` only. It still compiles and works on this board, soft start included.
