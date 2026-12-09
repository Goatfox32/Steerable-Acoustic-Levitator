# Steerable Acoustic Levitator

A phased array of **72 ultrasonic transducers** that holds a small foam bead or a water droplet in mid-air with sound, and steers it in 3D from a PC terminal or a joystick.

Final project for BCIT ELEX 7820 Real-Time Embedded Systems, by Jacob Edwards & Braden Vanderwoerd. It was an open-ended project: we were given an STM32F767 board and no lab manual or reference design, so the concept, hardware, firmware and test setup were all our own.

![Assembled levitator: two bowls on spacers](docs/images/assembly.png)

## Demo

| Steering a foam bead | Levitating water |
|:---:|:---:|
| <a href="https://youtube.com/shorts/CWqnRca5yMk"><img src="https://img.youtube.com/vi/CWqnRca5yMk/hqdefault.jpg" width="300" alt="Foam bead being steered in mid-air"></a> | <a href="https://youtube.com/shorts/xlxMcuJhVY0"><img src="https://img.youtube.com/vi/xlxMcuJhVY0/hqdefault.jpg" width="300" alt="Water droplet levitating between the bowls"></a> |
| [Watch on YouTube](https://youtube.com/shorts/CWqnRca5yMk) | [Watch on YouTube](https://youtube.com/shorts/xlxMcuJhVY0) |

---

**Final report:** [docs/Levitator_Final_Report.pdf](docs/Levitator_Final_Report.pdf) · **Slides:** [docs/Levitator_Presentation.pdf](docs/Levitator_Presentation.pdf) · **Proposal:** [docs/Levitator_Proposal.pdf](docs/Levitator_Proposal.pdf)

## Contents

1. [Demo](#demo)
2. [How it works](#how-it-works)
3. [Hardware](#hardware)
4. [Firmware](#firmware)
5. [Running the levitator](#running-the-levitator)
6. [Commands](#commands)
7. [Joystick control](#joystick-control)
8. [Safety and fault handling](#safety-and-fault-handling)
9. [Troubleshooting](#troubleshooting)
10. [Repository layout](#repository-layout)

---

## How it works

### The acoustic trap
Two bowls of 36 transducers face each other. Each transducer emits 40 kHz ultrasound (wavelength λ ≈ 8.6 mm in air). When every wave arrives at the same point **in step**, each bowl focuses its sound there. Driving one bowl **180° out of phase** with the other turns the two foci into a standing wave with a **pressure node** at that point. The acoustic radiation force pushes a small object into the node and holds it there, against gravity.

To **move** the bead, the firmware recomputes the 72 phases for a new trap position and loads them. Nothing mechanical moves: the node slides and the bead follows.

For a trap at point **p**, transducer *i* at position **rᵢ** is delayed by

```
qᵢ = −16 · |p − rᵢ| / λ   (mod 16)       + 8 steps on the bottom bowl
```

in units of 1/16 of a cycle (22.5°). Transducers that are farther away fire earlier, so all waves arrive at **p** together.

### Generating 72 phase-shifted 40 kHz signals
No CPU time is spent on the waveforms. One 40 kHz cycle is split into **16 steps** of 1.565 µs:

- **TIM1 and TIM8** run in sync at 216 MHz. Each overflow or compare event marks one step (39.94 kHz overall).
- **Six DMA2 streams**, one per GPIO port (B, C, D, E, F, G), each copy one 32-bit word per step from RAM into that port's **BSRR** register. Each word sets and clears exactly the transducer pins on that port.
- A 6 × 16 word pattern buffer (384 bytes) describes every channel's phase. Changing the trap means rewriting that buffer. The DMA keeps playing it in a circle forever.

Each channel is a 50 % duty square wave whose start step equals its phase.

### Trap quality (simulated)
A host simulation of the Gor'kov potential, using the real bowl geometry and firmware phases, gives this trap stiffness relative to the centre:

| Trap position | Trap lands within | Sideways stiffness | Vertical stiffness |
|---|---|---|---|
| Centre | 0.00 mm | 100 % | 100 % |
| z = 8 mm | 0.03 mm | 99 % | 98 % |
| z = 16 mm | 0.06 mm | 94 % | 96 % |
| x = 8 mm | 0.16 mm | 94 % | 96 % |

These are ideal-model figures (point sources, no phase errors). Real performance will be lower.

---

## Hardware

### Bill of materials (main parts)

| Part | Qty | Notes |
|---|---|---|
| STM32 NUCLEO-F767ZI | 1 | 216 MHz Cortex-M7 |
| Manorshi MSO-P1Z1040DH07T transducer | 72 | 40 kHz, Ø9.8 mm |
| L293D quad half-H driver | 18 | 9 per driver board, 4 channels each |
| Driver PCB (4-layer, JLCPCB) | 2 | Board A (top bowl), board B (bottom bowl). KiCad files in [`hardware/`](hardware/) |
| LM2596 buck module | 1 | 5 V logic supply |
| Bench power supply | 1 | VS for the drivers, current limited (about 0.63 A at 20 V with both bowls running) |
| 3D-printed bowls | 2 | Same frame, top one flipped |
| 3D-printed spacers | 3 + 3 | Upper (between bowls) and lower (legs) |
| M5 rod or bolts | 3 | Through the spacers and flanges |
| TI BOOSTXL-EDUMKII | 1 | Optional: joystick control |

### Photos

| | |
|---|---|
| ![The levitator](docs/images/photos/levitator.jpg) | ![Bowls close up](docs/images/photos/bowls_closeup.jpg) |
| The levitator: two bowls of 36 transducers on M5 rods | Bowls close up |
| ![Driver board](docs/images/photos/driver_board.jpg) | ![Driver boards in their trays](docs/images/photos/driver_stack.jpg) |
| Driver board: 9 × L293D, ribbon to the bowl on the right | Both driver boards in their stacking trays |

![Whole system on the bench](docs/images/photos/system_overview.jpg)
*The whole system: levitator, driver boards, Nucleo, joystick, LM2596 and bench supply.*

![Controller side](docs/images/photos/control_bench.jpg)
*Nucleo and joystick BoosterPack wired to the driver boards.*

### Bowls and frame
Each bowl holds 36 transducers on a 60 mm radius sphere, all aimed at the shared centre, in three rings:

| Ring | Polar angle | Count |
|---|---|---|
| 1 | 11.5° | 6 |
| 2 | 23.0° | 12 |
| 3 | 34.5° | 18 |

Both bowls use the same printed frame. The top one is flipped about the Y axis, so the alignment notches (+Y, "front") stay on the same side. The **transducer placement differs** between the two. Because the top frame is flipped, its seats are populated in mirrored order, so that OUTn on board A sits directly above OUTn on board B. The firmware records this in `s_hole_of[]` in [`app/geometry.c`](app/geometry.c). The 88.5 mm upper spacers put both sphere centres at the same point, 120 mm face to face.

![Bowl drawing](docs/images/bowl.png)

| Upper spacer (between flanges) | Lower spacer (legs) |
|---|---|
| ![Upper spacer](docs/images/spacer_upper.png) | ![Lower spacer](docs/images/spacer_lower.png) |

Before fitting transducers, push a Ø7 mm drill through each lead hole. The printed bowl can have a thin membrane at the bottom of each pocket.

### Electronics
Full schematic: **[docs/LevitatorSystemRevA.pdf](docs/LevitatorSystemRevA.pdf)** (system power, Nucleo header connections, both driver boards, both arrays). The Nucleo header sheet in the PDF shows the original Rev A pin assignment. The current wiring is the REV B pin map below.

**System power and connections**

![System power and connections](docs/images/sch_system.png)

**Driver board** (one per bowl: 9 × L293D, 36 channels, enables tied together with a pull-down, see the note below)

![Driver board schematic](docs/images/sch_driver.png)

**Transducer array** (viewed from above, FRONT = notch side; both bowls use this OUTn layout)

![Transducer array layout](docs/images/sch_array.png)

- **Signal path:** Nucleo GPIO → driver board input INn → L293D → OUTn → ribbon conductor n → transducer seat OUTn.
- **Enables:** all L293D enables on a board are tied to one line with a pull-down. A_EN = **PB8**, B_EN = **PB9**. Low = drivers silent.
  - The PCB has 10 kΩ (R1). That is too weak: the 18 enable inputs each source up to ~10 µA when low, which lifts the line to ~1.7 V, between the L293D's low (< 1.5 V) and high (> 2.3 V) thresholds, so the drivers half-turn-on whenever the Nucleo is off or in reset. **A 1 kΩ resistor is fitted in parallel with R1 (≈ 0.9 kΩ total)** on both boards.
- **Power:** VCC1 = 5 V from the LM2596, which runs off VS. VCC2 = VS from the bench supply. Start low with a current limit.
  - Expected current: at 20 V, ~0.13 A with both boards idle (EN low) and ~0.63 A with both bowls running, the same whether the trap is still or moving; it rises with VS. A noticeably higher current, or one L293D running hot, points to a shorted transducer on that chip's outputs.
  - Maximum VS is set by the 470 µF bulk capacitor's rating (stay ~20 % under it). 15 V is the normal operating point.
- **Ground:** tie each driver board's J1-19 and J2-19 to Nucleo GND (board A: CN12-63 / CN12-54, board B: CN11-60 / CN11-49). The bench supply output should float (not linked to earth); the Nucleo is earthed through USB.
- **Wiring sheet:** [docs/Nucleo_Morpho_Wiring_revB.pdf](docs/Nucleo_Morpho_Wiring_revB.pdf) shows every Nucleo morpho pin and what it connects to.
- **Array wiring:** viewed from above, FRONT = notch side, each ring numbered clockwise from the front. **OUTn on board A sits directly above OUTn on board B.**

### Pin map (REV B)

| Function | Pin | Nucleo header |
|---|---|---|
| A_EN (board A enable) | PB8 | CN12-3 |
| B_EN (board B enable) | PB9 | CN12-5 |
| E-stop (blue USER button) | PC13 | on board |
| DBG timing pin | PA3 | CN12-37 |
| PC serial (ST-LINK) | PD8 / PD9 | via USB |
| Joystick X / Y | PA4 / PA5 | CN11-32 / CN12-11 |
| Joystick buttons S1 / S2 | PB6 / PB12 | CN12-17 / CN12-16 |

<details>
<summary>All 72 transducer channels</summary>

| IN / OUT | Board A (top) | Board B (bottom) |
|---|---|---|
| 1 | PB5 | PF7 |
| 2 | PF5 | PF6 |
| 3 | PB4 | PD2 |
| 4 | PF4 | PC11 |
| 5 | PB15 | PC2 |
| 6 | PE8 | PC12 |
| 7 | PD13 | PC3 |
| 8 | PF10 | PC0 |
| 9 | PD12 | PD4 |
| 10 | PE7 | PD3 |
| 11 | PD11 | PD5 |
| 12 | PD14 | PG2 |
| 13 | PE10 | PD6 |
| 14 | PD15 | PG3 |
| 15 | PE12 | PD7 |
| 16 | PF14 | PE2 |
| 17 | PE14 | PE3 |
| 18 | PE9 | PE4 |
| 19 | PE15 | PC10 |
| 20 | PB1 | PE5 |
| 21 | PE13 | PF1 |
| 22 | PE11 | PF2 |
| 23 | PF13 | PF0 |
| 24 | PF3 | PF8 |
| 25 | PF12 | PD1 |
| 26 | PF15 | PF9 |
| 27 | PG14 | PD0 |
| 28 | PF11 | PG1 |
| 29 | PB10 | PG0 |
| 30 | PE0 | PC9 |
| 31 | PD10 | PE1 |
| 32 | PG8 | PE6 |
| 33 | PB2 | PG9 |
| 34 | PG5 | PG15 |
| 35 | PG4 | PG12 |
| 36 | PB11 | PG10 |

Source of truth: [`app/pinmap.c`](app/pinmap.c).
</details>

---

## Firmware

FreeRTOS on the STM32F767ZI, built with STM32CubeIDE. All application code is in [`app/`](app/). CubeMX-generated code is in `Core/`.

### Tasks

| Task | Priority | Runs | Job |
|---|---|---|---|
| Safety | 5 (highest) | E-stop notification, or every 200 ms | Turns an e-stop into a FAULT |
| Motion | 4 | 200 Hz | Moves the trap toward its target with a speed and acceleration limit, computes and loads the phases |
| Command | 3 | When a UART line arrives | Parses and checks commands |
| Joystick | 3 | 50 Hz | Reads the joystick and buttons, sends targets |
| Report | 1 | 1 Hz | Prints state changes, supervises the watchdog |

### Modules

| File | Purpose |
|---|---|
| `phase_engine.c` | Timers + DMA, builds the 16-step BSRR pattern from 72 phases |
| `pinmap.c` | Which GPIO pin drives each channel |
| `geometry.c` | Transducer positions, wiring (channel → bowl hole) |
| `trap.c` | Trap position → 72 phases (portable C, also runs on the PC) |
| `motion.c` | Motion task: mailbox, speed/acceleration profile, workspace limits |
| `system.c` | State machine and driver enables |
| `command.c` | UART receive (DMA + idle line) and the command parser |
| `joystick.c` | ADC (DMA) joystick and buttons |
| `log.c` | Thread-safe `log_printf` (mutex + interrupt-driven transmit) |
| `app_tasks.c` | Task creation, safety task, e-stop ISR, watchdog supervisor |
| `debug.c` | Cycle counter, DBG pin, boot-time `printf` |

### Measured timing (−O2)
| Operation | Time |
|---|---|
| `trap_compute` (72 channels) | 27 µs |
| `pe_set_phases` (encode pattern) | 109 µs |
| Full trap update | ~136 µs, 2.7 % of the 5 ms motion period |

---

## Running the levitator

### 1. Connect a terminal
1. Plug the Nucleo's ST-LINK USB into the PC.
2. Find the port: Device Manager → Ports → *STMicroelectronics STLink Virtual COM Port (COMx)*.
3. PuTTY (or any serial terminal):
   - Connection type **Serial**, port **COMx**, speed **115200**, 8N1, flow control **None**
   - Terminal: Local echo **Force on**, Local line editing **Force on**
4. Press the black **RESET** button. You should see:
   ```
   Levitator boot
   READY
   STATE IDLE
   ```

### 2. Power up
1. Nucleo USB first, and wait for `STATE IDLE`.
2. VS driver supply (bench supply, current limited). This also powers the 5 V logic through the LM2596. Start around 10 V with a 1.5 A limit, and raise it in steps.
3. Type `ARM`. The transducers turn on with a trap at the centre.

**Shut down:** `DISARM` → VS off.

### 3. Levitate a bead
1. `ARM`, then `GOTO 0 0 0`.
2. Place a 1-3 mm foam bead at the centre with a fine mesh spoon, then lower the spoon away.
3. If it won't hold, raise VS in small steps while watching the supply current and the L293D temperatures.
4. Move it gently: `SPEED 5`, `GOTO 0 0 2`, `GOTO 0 0 -2`, `GOTO 0 0 0`.

**Water droplets** (1-2 mm) need more drive than foam. Hang a droplet on a blunt syringe needle, bring it to the centre from the side, then slowly pull the needle away.

Keep your head out of the gap between the bowls. The sound pressure there is very high even though 40 kHz is inaudible.

---

## Commands

Commands are not case-sensitive. Each one gets a reply: `OK`, a value, or `ERR <reason>`.

| Command | What it does | Example |
|---|---|---|
| `PING` | Link check, replies `PONG` | `PING` |
| `ARM` | Drivers on, trap at the centre | `ARM` |
| `DISARM` | Drivers off | `DISARM` |
| `RESET` | Clears a FAULT (the e-stop button must be released) | `RESET` |
| `GOTO x y z` | Moves the trap to a point in mm (must be armed) | `GOTO 0 0 2` |
| `STATUS` | State, fault code, position (µm), worst update time, UART error counts | `STATUS` |
| `SPEED` | Shows the maximum speed | `SPEED` |
| `SPEED v` | Sets the maximum speed in mm/s, 1 to 50 (default 20) | `SPEED 10` |
| `JOY` | Shows the raw joystick readings and buttons | `JOY` |
| `JOY ON` / `JOY OFF` | Joystick control on or off (the stick must be centred) | `JOY ON` |

### Coordinates and limits
- Origin at the centre between the bowls. **+z** = up (top bowl), **+y** = front (notch side).
- Workspace: **|x| ≤ 8 mm, |y| ≤ 8 mm, |z| ≤ 16 mm** (`LIMIT_XY_MM`, `LIMIT_Z_MM` in `app/motion.h`). Targets outside are rejected.
- Moves ramp up and down at 200 mm/s² (`MOTION_ACCEL_MMPS2` in `app/motion.c`), so the bead isn't thrown at the start or end of a move.

### States
```
BOOT → IDLE ──ARM──► HOLDING ◄──► MOVING
         ▲  ◄──DISARM───┘
         └──RESET── FAULT ◄── e-stop / error (from any state)
```
The drivers are only on in **HOLDING** and **MOVING**. State changes are printed automatically (`STATE ...`).

---

## Joystick control

Uses a TI **Educational BoosterPack MKII**, connected with jumper wires (3.3 V only, **never 5 V**):

| BoosterPack | Signal | Nucleo |
|---|---|---|
| J1.1 | 3.3 V | CN11-16 |
| J2.20 | GND | CN12-9 |
| J1.2 | Joystick X | PA4 (CN11-32) |
| J3.26 | Joystick Y | PA5 (CN12-11) |
| J4.33 | S1 (up) | PB6 (CN12-17) |
| J4.32 | S2 (down) | PB12 (CN12-16) |

| Control | Moves |
|---|---|
| Stick left / right | x |
| Stick forward / back | y |
| Hold S1 | z up |
| Hold S2 | z down |

- `ARM`, then `JOY ON` with the stick centred.
- The stick sets the **speed**: full deflection = the `SPEED` setting, the buttons move z at 60 % of it. Let go and the bead stays put.
- `GOTO` still works while the stick is centred. Any FAULT turns joystick control off.
- If an axis moves the wrong way, flip `JOY_X_SIGN` or `JOY_Y_SIGN` in `app/joystick.c`.

---

## Safety and fault handling

| Event | Response |
|---|---|
| **E-stop** (blue USER button) | The interrupt clears both driver enables with one register write, then the Safety task latches **FAULT**. Releasing the button does not restart anything: `RESET`, then `ARM` |
| A task stops responding | The watchdog supervisor sees a missing check-in, enters FAULT, and the IWDG resets the board within 3 s |
| Stack overflow, malloc failure | Drivers off, halt, watchdog reset |
| Bad command / out-of-range input | Rejected with a specific `ERR` message, nothing changes |
| Invalid phase data | Rejected as a whole, the running pattern is untouched |

Fault codes (`STATUS`): `1` e-stop, `2` phase engine failed at boot, `3` link, `4` watchdog.

---

## Troubleshooting

| Symptom | Likely cause / fix |
|---|---|
| `Levitator boot` keeps repeating | The board is being reset by the watchdog. Run it in the debugger and press Pause to see where it is stuck |
| `ERR not armed` | Send `ARM` first |
| `ERR not IDLE or e-stop latched` | Already armed, or in FAULT. Check `STATUS`, then `RESET` |
| `ERR outside workspace` | Target is beyond the limits above |
| `ERR stick not centred or not connected` | Let go of the stick before `JOY ON`, and check the wiring |
| Garbage in the terminal | Speed is not 115200 |
| PuTTY won't open the port | Another program has it open |
| Bead won't levitate | Check transducer polarity, bowl alignment, and drive voltage, in that order |

---

## Repository layout

```
app/        application firmware (phase engine, trap maths, tasks)
Core/       CubeMX-generated startup, peripherals, FreeRTOS config
Drivers/    STM32 HAL and CMSIS
Middlewares/FreeRTOS
host/       PC test programs (trap check, field simulation)
hardware/   KiCad (driver PCB, system schematic), mechanical CAD, pin map, BOM, transducer test log
docs/       final report (Levitator_Final_Report.pdf), schematic PDF, wiring sheet, drawings, photos
ELEX7820_Levitator.ioc   CubeMX configuration
```

## References
- A. Marzo, A. Barnes, B. W. Drinkwater, "TinyLev: A multi-emitter single-axis acoustic levitator," *Review of Scientific Instruments*, 2017.
- A. Marzo, B. W. Drinkwater, "Holographic acoustic tweezers," *PNAS*, 2019.
- A. Marzo et al., "Holographic acoustic elements for manipulation of levitated objects," *Nature Communications*, 2015.
