# TempoTrackingMetronome

## Project purpose
This project implements a real-time tempo-aware metronome using an ESP32 microcontroller.  
The device captures audio through an INMP441 I2S microphone, estimates the tempo of the played melody in real time, compares it to a user-defined target BPM, and provides feedback via a web interface and haptic output.

The system is intended for instrument practice and tempo correction during training or performance.

---

## Hardware used

### Core components
- ESP32 (main controller)
- INMP441 I2S microphone
- DRV2605L haptic driver + LRA vibration motor
- USB power (prototype)
- Wi-Fi (ESP32 built-in)

---

## INMP441 wiring (current pin mapping)

| INMP441 Pin | ESP32 Pin |
|------------|-----------|
| SCK (BCLK) | GPIO 26 |
| WS (LRCLK) | GPIO 25 |
| SD (DOUT) | GPIO 33 |
| L/R | 3.3V |
| VDD | 3.3V |
| GND | GND |

Notes:
- L/R tied to 3.3V selects the left channel
- INMP441 operates at 3.3V only

---

## Repository structure

```bash
TempoTrackingMetronome
├── components
│   └── btt
│       ├── BTT.h
│       ├── CMakeLists.txt
│       └── src
│           ├── BTT.c
│           ├── DFT.c
│           ├── DFT.c.old.txt
│           ├── DFT.h
│           ├── DFT.h.old
│           ├── fastsin.c
│           ├── fastsin.h
│           ├── Filter.c
│           ├── Filter.h
│           ├── Statistics.c
│           ├── Statistics.h
│           ├── STFT.c
│           └── STFT.h
├── CMakeLists.txt
└── main
├── CMakeLists.txt
└── TempoTrackingMetronome.c
```

This is a minimal ESP-IDF project:
- TempoTrackingMetronome.c contains all application logic
- No additional components or directories are used

---

## Software stack

### Firmware
- ESP-IDF
- I2S driver for audio acquisition
- Wi-Fi stack for communication
- Tempo processing logic
- I2C control for the haptic driver

### UI
- Web application running on a PC
- Used to set target BPM, tolerance, and display tempo feedback

---

## ESP-IDF setup and build pipeline

### 1. Install ESP-IDF (once per machine)

```bash
cd esp-idf
./install.sh
source ./export.sh
cd TempoTrackingMetronome
idf.py set-target esp32
idf.py menuconfig
idf.py build
idf.py flash
```
