# Compare ISV Data in a Notebook (AS7341 & VEML3328, Processed Separately)

## Reference
- `G:\My Drive\Colab Notebooks\Data Clean-up and Preprocessing.ipynb` — how the `_mean` files were produced and normalised
- `G:\My Drive\1. Masters\PAR_Measurement\7. Testing\Inter-sensor_Variability\compare_isv.py` — earlier single-script version of this analysis (both sensors combined, wrote to `comparison\`); reuse its analysis logic and figure layouts, but follow the structure and output paths below

## Input Data
`G:\My Drive\1. Masters\PAR_Measurement\7. Testing\Inter-sensor_Variability\{AS7341,VEML3328}\`

- Each sensor folder has 6 unit folders:
  - AS7341: `000_0`, `000_1`, `000_2`, `011_0`, `011_1`, `011_2`
  - VEML3328: `000_0`, `000_1`, `000_2`, `100_0`, `100_1`, `100_2`
- Each unit folder holds 22 processed `_mean` CSVs (one per light input), produced by `process_isv.py`:
  - AS7341 `AS7341_<unit>_<light>_<intensity>_mean.csv` — columns `ATIME,ASTEP,Ch1..Ch8,Clear,NIR,Gain`, 10 rows (one per ADC setting)
  - VEML3328 `VEML3328_<unit>_<light>_<intensity>_mean.csv` — columns `Int_Time,Red,Green,Blue,Clear,NIR,Gain,DGain`, 4 rows
- Values are already normalised: mean counts ÷ (t_int × gain) → counts s⁻¹ per unit gain. Do not renormalise. Gain/DGain = 1 throughout.
- Light inputs (filename tokens): `BLUE, GREEN, RED, COOL_WHITE, WARM_WHITE, IR` × intensities `1, 4, 7, 10` (IR only 1 and 10) = 22 combos.

### ADC settings

AS7341 — 10 (ATIME, ASTEP) settings forming 5 equal-t_int pairs, t_int = 2.78e-6 × (ATIME+1) × (ASTEP+1):

| t_int (ms) | split A | split B |
|---|---|---|
| 10.0 | (5, 599) | (11, 299) |
| 50.0 | (29, 599) | (59, 299) |
| 100.1 | (59, 599) | (119, 299) |
| 500.4 | (74, 2399) | (149, 1199) |
| 1000.8 | (19, 17999) | (149, 2399) |

VEML3328 — 4 `Int_Time` codes: 0 = 50 ms, 1 = 100 ms, 2 = 200 ms, 3 = 400 ms.

## Task
Write notebook code (pandas + matplotlib) as **three blocks of top-level cells** in a single notebook — no `main()` function or `__main__` guard. AS7341 and VEML3328 are processed **separately**: inside every block, a clearly marked `AS7341` section and `VEML3328` section (markdown headings), sharing small helper functions defined once at the top of the notebook.

### Block 1 — Import all data (+ visible subset for checking)
- Read all `_mean` CSVs of one sensor into a single tidy long table: `unit, light, intensity, setting, t_int_ms, channel, value`. Setting = `ATIME/ASTEP` for AS7341, `IT0..IT3` for VEML3328; t_int_ms from the table above; order settings by t_int.
- Display a subset so the user can verify the import is done properly: number of files loaded per unit, the combined table's shape, and one worked example — the raw rows of one chosen `_mean` file shown next to the parsed long-table rows derived from it.

### Block 2 — ADC settings comparison (per sensor section)
For each sensor unit and each channel, compare normalised values across settings.

- Per unit per channel: plot normalised response vs setting, one line per light input (22 lines). Show both absolute values (log y) and each line divided by its own across-setting mean, so flatness is directly visible.
- Quantify: per file/channel/setting compute % deviation from that file's across-setting mean for the channel; summarise per channel per setting across the 22 light inputs (median, min, max) as table + plot.
- AS7341 only: for each equal-t_int pair compute the ratio of the two splits' values (split B ÷ split A) per file/channel, with summary table and boxplot. Systematic ≠ 1 indicates dependence on the ATIME/ASTEP split rather than t_int (e.g. light-source flicker aliasing).
- Flag failure regimes: saturation at long t_int / high signal and quantisation bias/noise at short t_int / low signal (use estimated raw counts = value × t_int against the 60000 / 20 count thresholds); % deviation vs estimated counts scatter with the threshold lines.
- VEML3328: the same across-setting % deviation comparison over its 4 `Int_Time` settings.

### Block 3 — Sensor response to the same light inputs (per sensor section)
For each light input (light × intensity), compare the six units of the sensor type, per channel. No cross-sensor comparison.

- Response value per unit = mean of that file's normalised values across settings (valid if Block 2 shows setting-independence; otherwise use the recommended best setting and say so).
- Per channel: plot response vs light input (22 categories, recorded order), one series per unit. Use Clear as the scalar summary channel where a single value is needed.
- Heatmap of inter-sensor variability — CV across the 6 units for every channel × light input.
- Per light input: each unit's relative channel profile (channels normalised to the unit's own max) overlaid across units, to compare spectral shape independently of absolute sensitivity.

## Output
- Notebook: `G:\My Drive\1. Masters\PAR_Measurement\8. Data Processing\Scripts\compare_isv.ipynb`
- Figures (PNG) → `G:\My Drive\1. Masters\PAR_Measurement\8. Data Processing\Figures\{AS7341,VEML3328}\`
- Summary tables (CSV) → `G:\My Drive\1. Masters\PAR_Measurement\8. Data Processing\Tables\{AS7341,VEML3328}\`
- Create the output folders if missing. Since folders are per sensor, prefix saved files with the block name instead: `import_` (Block 1 combined long table), `adc_` (Block 2), `resp_` (Block 3).

## Notes
- Notebook style: independent top-level cells, no main function; figures display inline and are also saved to the output paths.
- Do not run the notebook — the user runs the cells and checks the outputs herself.
- `_mean` values are normalised counts s⁻¹; do not divide by t_int/gain again.
- AS7341 settings 5/599 and 11/299 (the 10 ms pair) show quantisation bias and all-zero rows; keep them visible in the Block 1 import display but exclude them from the Block 2 and Block 3 comparisons (as done in `compare_isv.py`), and print a note in the notebook when the exclusion is applied. VEML3328's lowest setting is 50 ms and stays in.
- IR was measured at intensities 1 and 10 only — expect gaps at 4 and 7.
- Plot light inputs in recorded order: BLUE, GREEN, RED, COOL_WHITE, WARM_WHITE, IR × intensity 1, 4, 7, 10 (IR only 1 and 10).
- Channel peak wavelengths (for plot labels): AS7341 Ch1–Ch8 = 415, 445, 480, 515, 555, 590, 630, 680 nm; VEML3328 Blue = 470 nm, Green = 560 nm, Clear = 590 nm, Red = 610 nm, NIR = 825 nm.
- Intensity tokens (1/4/7/10) are source settings, not physical units — label them as recorded.
- 12 units × 22 light inputs × 2 sensor types: aggregate with loops/glob over unit folders and filename tokens (`<sensor>_<unit>_<light>_<intensity>_mean.csv`).
