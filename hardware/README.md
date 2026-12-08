# Hardware

| Folder / file | Contents |
|---|---|
| `kicad/driver_board/` | Driver PCB (KiCad): 9 × L293D, 36 channels, 4-layer 100 × 100 mm. One board per bowl. |
| `kicad/driver_board/production/` | What was sent to JLCPCB: Gerber + drill zip, BOM, positions, netlist |
| `kicad/system/` | System schematic (hierarchical): power, Nucleo connections, both driver boards, both arrays. Custom symbols in `Levitator_Lib.kicad_sym` (loaded by the project's `sym-lib-table`). PDF: [`../docs/LevitatorSystemRevA.pdf`](../docs/LevitatorSystemRevA.pdf) |
| `mechanical/` | Parametric bowl and spacers (CadQuery, `levitator_mech.py`), STEP/STL exports, transducer positions |
| `test/Transducer_Test_Log.xlsx` | Transducer screening, bowl assembly map (which transducer is in which seat), calibration sheet |
| `Levitator_Pin_Map_revB.csv` | Nucleo pin → driver input → OUTn, REV B (matches `app/pinmap.c`) |
| `Levitator_BOM.xlsx` | Bill of materials |

Wiring sheet for the Nucleo morpho headers: [`../docs/Nucleo_Morpho_Wiring_revB.pdf`](../docs/Nucleo_Morpho_Wiring_revB.pdf).

Open the KiCad projects with KiCad 10.
