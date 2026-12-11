# Writing Feedback Log — MSc Thesis (PAR_Measurement)

Maintained by the writing assistant. Append new feedback entries at the bottom; keep prior entries for reference. When Sarah asks for feedback / previous comments on entering the writing workspace, display the most recent relevant entry.

---

## FB-2026-10-23 — Evaluation of design chapters (Ch. 3, 4.1, 4.2, 4.3)

### State of the design chapters

| Chapter | File | State |
|---|---|---|
| 3 System Overview | `3_1_system_overview.tex` | Unwritten (comments only) |
| 4.1 Hardware Design | `4_1_hardware_design.tex` | Partial — sensor selection + chain; no selection decision, no packaging |
| 4.2 Firmware Design | `4_2_firmware_design.tex` | Unwritten (comments only) |
| 4.3 Testing Rig Design | `4_3_testing_rig_design.tex` | Partial — section skeleton present, several thin/empty subsections |

### Gaps — 4.1 Hardware Design

- **G-01** No sensor requirements stated. *(Format revised 2026-12-08 per D-03: the SR/SS ID-table format is void — requirements go in a numbered "shall" list, Naveed Ch. 3 style.)*
- **G-02** No quantitative comparison table of AS7341 / AS7343 / VEML3328 against your stated considerations (temperature, sensitivity, cost, power). Claims are unevidenced.
- **G-03** No explicit sensor selection decision or rationale. Text says both AS7341 and VEML3328 go onto chain boards, but the choice is never framed as a decision.
- **G-04** Spectral match to the PAR band (400–700 nm) is not discussed. The figures show responsivity but no comparison to the ideal PAR response or any figure of merit.
- **G-05** Packaging / epoxy-resin potting is flagged in a comment but absent from the text.
- **G-06** No PCB design detail: layer stack, power distribution across the chain, interconnects/cabling between modules.
- **G-07** `fig:sensor_chain_PCB` is commented out — the chain board layout is never shown.
- **G-08** Mechanical spacing of sensors stated but not justified against measurement objectives.

### Gaps — 4.3 Testing Rig Design

- **G-09** Requirements are a bare `enumerate` without "shall"-statement phrasing. *(Format revised 2026-12-08 per D-03: numbered "shall" list is correct house style — no ID table needed; items should be full sentences ending in full stops.)*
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

### Open decisions (RESOLVED 2026-12-08 — see FB-2026-12-08)

- **D-01** ✅ Chapter 3 carries the deployment/sea-ice context (§3.3 operating environment); lit review keeps the science context.
- **D-02** ✅ Split: system-level requirements in Ch 3, sensor-specific requirements in 4.1 alongside the selection decision.
- **D-03** ✅ Requirement tables with ID columns (UG REF-01 convention) are NOT used. Requirements are numbered "shall" lists; no UG tabulation style. House style taken from the two theses in `Old MSc Theses`.
- **D-04** ✅ Epoxy/potting marked with `\todo` and back-filled when the work is finalised.
- **D-05** ✅ Typo/formatting items held for a dedicated proofing pass at the end.

---

## FB-2026-12-08 — Decisions resolved; house style extracted from Old MSc Theses

Sarah gave verdicts on D-01 to D-05 (recorded above). D-03 supersedes the UG-report tabulation
conventions in `WRITING_PROMPT.md` and `WRITING_TASTE_PROFILE.md` — those files have been corrected.
The authoritative house style is the two theses in `3. Writing and Research Outputs/Old MSc Theses`
(Naveed Mohammad 2022; Daryn Bright 2024), examined 2026-12-08.

### House style conventions (from the two reference theses)

1. **Requirements/specifications** — numbered lists of "shall" statements (Naveed Ch. 3 model),
   e.g. *"The CDC Unit shall have a maximum power consumption of 6W."* Items are full sentences
   ending in full stops, introduced by a prose lead-in ending in a colon. No ID columns (no SR-01/REF-01),
   no requirement tables. These lists serve as "a check list for design".
2. **Tables** — for data/parameter/result content only (never requirement IDs). Caption ABOVE the
   table: `Table C.N: Descriptive sentence.` Attribution is inline in the caption via bracketed
   reference or "taken from [x]"/"adapted from [x]" — there is NO "Source:" line. Tables are always
   referenced from the text first ("Table 5.2 shows...").
3. **Design decisions** — narrative of alternatives → comparison (often a table of mass/size/cost/
   complexity-type metrics) → justified choice in prose ("For these reasons, it was chosen to
   continue the gearbox design with this latest conceptual design.").
4. **Chapter structure** — design chapters titled "Design Description"/"Mechatronic Design of X"
   with hardware, embedded, and subsystem subsections; results chapters titled "Experimental
   Testing of X" with simulation vs physical test subsections and "Results and Analysis";
   chapter ends with a "Summary" section (Daryn) or a closing comparison chapter (Naveed).
5. **Figure captions** — below figure: `Figure C.N:` + descriptive full sentence(s) + full stop;
   multi-part figures explained in the caption ("Subfigures (a) - (d) shows..."); borrowed images
   attributed inline ("Image taken from [44]." or bare "[22]" at caption end).
6. **Numbering** — figures/tables/equations chapter-scoped (Figure 5.2, Table 7.2, Equation 5.1 /
   "(5.1)" right-aligned); sections decimal X.Y.Z; subfigures (a), (b), (c); appendices headed
   "APPENDIX N: TITLE" (Naveed) or continuing chapter numbering as "Appendix A" (Daryn).
7. **Voice/tense** — no first person in body; impersonal third person or passive ("the researcher"
   occasionally in Daryn). Methods/design: past tense passive ("These motors were chosen due to...");
   function description: present tense ("The CDC Unit receives the image data..."); results: past
   tense ("It was seen that..."); discussion/conclusion: present tense ("These results show...").
8. **Lists** — numbered lists for requirements; bullets reserved for enumeration/summary points
   (research outcomes, assumptions, chapter summaries). Full-sentence items end with full stops;
   keyword fragments carry no end punctuation. Lead-in sentences end with a colon.

### Notes for drafting

- G-01 and G-09 are restated as phrasing/format tasks (numbered "shall" lists), not table tasks.
- Word-count ceiling: 50 000 words excluding appendices and references (track as writing proceeds).

---
