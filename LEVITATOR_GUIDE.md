# Levitator Quick Guide

How to run the ELEX 7820 acoustic levitator from a PC terminal.

## 1. Connect

1. Plug the Nucleo's ST-LINK USB into the PC.
2. Find the COM port: Device Manager → Ports → *STMicroelectronics STLink Virtual COM Port (COMx)*.
3. Open PuTTY:
   - **Session:** Connection type **Serial**, port **COMx**, speed **115200**
   - **Connection → Serial:** 8 data bits, 1 stop bit, parity None, flow control **None**
   - **Terminal:** Local echo **Force on**, Local line editing **Force on**
4. Press the black **RESET** button on the Nucleo. You should see:
   ```
   Levitator boot
   READY
   STATE IDLE
   ```

## 2. Power up and shut down

**Power up (in this order):**
1. Nucleo USB, then wait for `STATE IDLE`
2. 5 V logic supply (LM2596)
3. VS driver supply (bench supply, current limited). Start low and raise it in steps.
4. Type `ARM` to turn the transducers on

**Shut down:** `DISARM` → VS off → 5 V off.

## 3. Commands

Commands are not case-sensitive. Each command gets a reply: `OK`, a value, or `ERR <reason>`.

| Command | What it does | Example |
|---|---|---|
| `PING` | Link check, replies `PONG` | `PING` |
| `ARM` | Drivers on, trap at the centre (IDLE → HOLDING) | `ARM` |
| `DISARM` | Drivers off (→ IDLE) | `DISARM` |
| `RESET` | Clears a FAULT (→ IDLE). The e-stop button must be released | `RESET` |
| `GOTO x y z` | Moves the trap to a point in mm. Must be armed | `GOTO 0 0 2` |
| `STATUS` | State, fault code, position (µm), worst motion update time, UART error counts | `STATUS` |
| `SPEED` | Shows the current maximum speed | `SPEED` |
| `SPEED v` | Sets the maximum speed in mm/s (1 to 50, default 20) | `SPEED 10` |
| `JOY` | Shows the joystick raw values and buttons | `JOY` |
| `JOY ON` / `JOY OFF` | Joystick control on or off. The stick must be centred when you turn it on | `JOY ON` |

**Coordinates:** origin at the centre between the bowls. +z = up (toward the top bowl, board A), +y = front (alignment notch side).

**Workspace limits:** |x| ≤ 8 mm, |y| ≤ 8 mm, |z| ≤ 16 mm (`LIMIT_XY_MM` / `LIMIT_Z_MM` in `app/motion.h`). Targets outside this box are rejected.

## 4. States

```
BOOT → IDLE ──ARM──► HOLDING ◄──► MOVING
         ▲  ◄──DISARM───┘
         └──RESET── FAULT ◄── e-stop / error (from any state)
```

- The drivers are only on in **HOLDING** and **MOVING**.
- `STATE ...` lines are printed automatically when the state changes (checked once per second).

## 5. Emergency stop

- Press the **blue USER button** on the Nucleo. The drivers turn off immediately and the system goes to **FAULT**.
- FAULT **latches**. Releasing the button does not turn anything back on.
- To recover: release the button → `RESET` → `ARM` (→ `JOY ON` if you were using the joystick).

Fault codes (shown by `STATUS`): `1` e-stop, `2` phase engine failed at boot, `3` link, `4` watchdog (a task stopped responding).

## 6. Joystick (TI Educational BoosterPack MKII)

| Control | Moves |
|---|---|
| Stick left/right | x |
| Stick forward/back | y |
| S1 (hold) | z up |
| S2 (hold) | z down |

- The stick sets the **speed**. Let go and the bead stays where it is. Full deflection = the `SPEED` setting. The z buttons move at 60 % of it.
- The joystick only works while the system is armed and after `JOY ON`. Any FAULT turns it off.
- `GOTO` still works while the stick is centred.

## 7. Common errors

| Message | Meaning / fix |
|---|---|
| `ERR not armed` | Send `ARM` first |
| `ERR not IDLE or e-stop latched` | Already armed, or in FAULT. Use `STATUS`, then `RESET` |
| `ERR outside workspace` | The target is beyond the limits in section 3 |
| `ERR bad number '...'` | Type plain numbers in mm, e.g. `2` or `-1.5` (not `2mm`) |
| `ERR stick not centred or not connected` | Let go of the stick before `JOY ON`, and check the wiring |
| `ERR line too long` | Commands are at most 64 characters |
| `WATCHDOG: missing 0x...` | A task stopped. The board resets itself within 3 s |
| `Levitator boot` repeating | The board keeps resetting. Run it in the debugger and press Pause to see where it is stuck |

## 8. First levitation checklist

1. `ARM`, then `GOTO 0 0 0`.
2. Place a foam bead (1-3 mm) at the centre with a mesh spoon, then lower the spoon away.
3. If the bead won't hold, raise VS in small steps. Watch the supply current and the L293D temperature.
4. Test motion gently: `SPEED 5`, `GOTO 0 0 1`, `GOTO 0 0 -1`, `GOTO 0 0 0`.
5. Keep your head away from the gap between the bowls. The sound pressure there is very high even though you can't hear it.
