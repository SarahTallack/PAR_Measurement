# Feedback — 2026-10-23 — Evaluation of design chapters (Ch. 3, 4.1, 4.2, 4.3)

Superseded entries live in `WRITING_FEEDBACK.md` (running log). This is the snapshot of this decision point.

### State of the design chapters

| Chapter | File | State |
|---|---|---|
| 3 System Overview | `3_1_system_overview.tex` | Unwritten (comments only) |
| 4.1 Hardware Design | `4_1_hardware_design.tex` | Partial — sensor selection + chain; no selection decision, no packaging |
| 4.2 Firmware Design | `4_2_firmware_design.tex` | Unwritten (comments only) |
| 4.3 Testing Rig Design | `4_3_testing_rig_design.tex` | Partial — section skeleton present, several thin/empty subsections |

### Gaps — 4.1 Hardware Design

- **G-01** No sensor requirements/specification table (SR/SS-style ID · category · description) despite house style requiring one.
- **G-02** No quantitative comparison table of AS7341 / AS7343 / VEML3328 against your stated considerations (temperature, sensitivity, cost, power). Claims are unevidenced.
- **G-03** No explicit sensor selection decision or rationale. Text says both AS7341 and VEML3328 go onto chain boards, but the choice is never framed as a decision.
- **G-04** Spectral match to the PAR band (400–700 nm) is not discussed. The figures show responsivity but no comparison to the ideal PAR response or any figure of merit.
- **G-05** Packaging / epoxy-resin potting is flagged in a comment but absent from the text.
- **G-06** No PCB design detail: layer stack, power distribution across the chain, interconnects/cabling between modules.
- **G-07** `fig:sensor_chain_PCB` is commented out — the chain board layout is never shown.
- **G-08** Mechanical spacing of sensors stated but not justified against measurement objectives.

### Gaps — 4.3 Testing Rig Design

- **G-09** Requirements are an `enumerate`, not the house-style numbered table (ID · category · description).
- **G-10** "3D Printed Parts" is too thin: no figure, no materials/printer settings, no alignment method.
- **G-11** Light input selection has no LED part-number/wavelength/luminous-intensity table, and no resistor-bank value table.
- **G-12** LED drive electronics unexplained (resistor-bank topology, switching/muxing between LEDs).
- **G-13** No description of how the light input is characterised (reference sensor, spectrometer, traceability).
- **G-14** No sensor/LED alignment verification procedure, despite alignment being a stated requirement.
- **G-15** No cross-reference to firmware/DAQ for data capture from the rig.
- **G-16** Stale commented-out figure blocks remain inline (rig_block_diagram, testing_rig_picture).

### Gaps — Chapters 3 and 4.2

Both empty. Proposed subsection outlines below.

### Proposed outline — Chapter 3 System Overview (`3_1_system_overview.tex`)

```
3.1 Introduction and chapter scope
3.2 System architecture
    3.2.1 High-level block diagram (sensors · MCU · PC)
    3.2.2 Sensor node and sensor chain topology
    3.2.3 Data-processing hierarchy (on-node vs on-PC)
3.3 Operating environment and deployment concept (sea-ice chain)
3.4 Signal and data flow (light → photodiode → I2C → MCU → PC)
3.5 Design approach and chapter linkage (how ch. 4–5 follow from this)
3.6 Chapter summary
```

### Proposed outline — Chapter 4.2 Firmware Design (`4_2_firmware_design.tex`)

```
4.2.1 Introduction and chapter scope
4.2.2 Microcontroller platform (STM32-Nucleo, toolchain, HAL/CubeMX)
4.2.3 Sensor drivers (AS7341, VEML3328; third-party libraries used and their limits)
4.2.4 I2C bus and multiplexer management (TCA9548A channel addressing, bus recovery)
4.2.5 Acquisition configuration (gain, integration time, sampling strategy, synchronisation across nodes)
4.2.6 Data formatting and transfer (frame format, transport to PC, timestamping)
4.2.7 Error handling and diagnostics (I2C faults, sensor timeout, channel enumeration)
4.2.8 Chapter summary
```

### Proposed additions to already-partial chapters

**4.1 Hardware Design** (new subsections, alongside existing):
- `4.1.1.x` Sensor requirements table (SR/SS format) — closes G-01
- `4.1.1.x` Quantitative sensor comparison table — closes G-02
- `4.1.1.x` Sensor selection and rationale — closes G-03, G-04
- `4.1.x` Sensor chain PCB design — closes G-06, G-07
- `4.1.x` Interconnects and power distribution — closes G-06
- `4.1.x` Packaging and potting — closes G-05

**4.3 Testing Rig Design** (new subsections / rework):
- Convert requirements to SR/SS table — closes G-09
- `4.3.x` LED selection table + resistor bank — closes G-11
- `4.3.x` LED drive electronics — closes G-12
- `4.3.x` Optical alignment and verification — closes G-14
- `4.3.x` Light input characterisation / reference traceability — closes G-13
- Expand "3D Printed Parts" with figure + alignment method — closes G-10

### Open decisions (awaiting verdicts)

- **D-01** Should Chapter 3 carry the deployment/sea-ice context, or keep it in the lit review / intro? (affects `3.2.3`/`3.3` above)
- **D-02** Should sensor requirements live in 4.1 (sensor selection) or in 3 (system requirements)? House style permits either.
- **D-03** Should the SR/SS/TR requirement tables use the same ID scheme as the UG PAR report (REF-01 convention)?
- **D-04** Is the epoxy/potting material work mature enough to write up now, or should it be flagged with a `\todo` marker and back-filled?
- **D-05** Do you want me to also flag the G-08 typo/formatting items now, or hold them for a proofing pass?

**Status:** awaiting Sarah's verdicts on D-01 through D-05.
