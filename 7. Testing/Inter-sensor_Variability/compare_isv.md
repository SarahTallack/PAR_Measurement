# Compare Inter-Sensor Variability Data (AS7341 & VEML3328)

## Reference
`G:\My Drive\Colab Notebooks\Data Clean-up and Preprocessing.ipynb`

## Input Data
`G:\My Drive\1. Masters\PAR_Measurement\7. Testing\Inter-sensor_Variability\{AS7341,VEML3328}\`
(Colab: `/content/drive/MyDrive/1. Masters/PAR_Measurement/7. Testing/Inter-sensor_Variability/{AS7341,VEML3328}`)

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
Write a Python script (pandas + matplotlib, as in the notebook) answering two questions from the `_mean` files.

### 1. How does varying the ADC settings change the sensor output?
For each sensor unit and each channel, compare normalised values across settings.

- Per unit per channel: plot normalised response vs setting, one line per light input (22 lines). Show both absolute values (log y) and each line divided by its own across-setting mean, so flatness is directly visible.
- Quantify: per file/channel/setting compute % deviation from that file's across-setting mean for the channel; summarise per channel per setting across the 22 light inputs (median, min, max) as table + plot.
- AS7341 equal-t_int pairs: for each pair compute the ratio of the two splits' values (split B ÷ split A) per file/channel. Systematic ≠ 1 indicates dependence on the ATIME/ASTEP split rather than t_int (e.g. light-source flicker aliasing).
- Flag failure regimes: settings where the response systematically falls (saturation at long t_int / high signal) or is noisy/biased (quantisation at short t_int / low signal).
- Repeat the across-setting comparison for VEML3328 across its 4 `Int_Time` settings.

### 2. How do the sensors respond to each light input?
For each light input (light × intensity), compare the six units of each sensor type, per channel.

- Response value per unit = mean of that file's normalised values across settings (valid if task 1 shows setting-independence; otherwise use the recommended best setting and say so).
- Per sensor type per channel: plot response vs light input (22 categories), one series per unit. Use Clear as the scalar summary channel where a single value is needed.
- Per sensor type: heatmap of inter-sensor variability — CV across the 6 units for every channel × light input.
- Per light input: each unit's relative channel profile (channels normalised to the unit's own max) overlaid across units, to compare spectral shape independently of absolute sensitivity.
- Optional: AS7341 vs VEML3328 comparison on Clear and NIR (the only channels both sensors have).

## Output
- Script saved as `compare_isv.py` in `Inter-sensor_Variability\`
- Figures (PNG) and summary tables (CSV) saved to `Inter-sensor_Variability\comparison\`

## Notes
- `_mean` values are normalised counts s⁻¹; do not divide by t_int/gain again.
- IR was measured at intensities 1 and 10 only — expect gaps at 4 and 7.
- Channel peak wavelengths (for plot labels): AS7341 Ch1–Ch8 = 415, 445, 480, 515, 555, 590, 630, 680 nm; VEML3328 Blue = 470 nm, Green = 560 nm, Clear = 590 nm, Red = 610 nm, IR = 825 nm.
- Intensity tokens (1/4/7/10) are source settings, not physical units — label them as recorded.
- 12 units × 22 light inputs × 2 sensor types: aggregate with loops/glob over unit folders and filename tokens (`<sensor>_<unit>_<light>_<intensity>_mean.csv`).
