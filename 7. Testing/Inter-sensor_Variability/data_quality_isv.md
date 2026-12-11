# Data Quality Issues — AS7341 & VEML3328

**Date:** 2026-11-13
**Scope:** all 264 datasets (132 AS7341 + 132 VEML3328 `_mean` files and their raw captures)
**Machine-readable list:** `data_quality_isv.csv` (one row per dataset: max raw count, saturated rows, raw all-zero rows, float-artifact cells, impossible-normalisation cells, median 10 ms deviation, zero channels split notable/expected)

## Summary

| # | Issue | Category | Datasets affected | Status |
|---|-------|----------|-------------------|--------|
| 1 | ADC saturation (raw ≥ 65535) | saturation | **0** | none found |
| 2 | Float artifacts ("999999" tails) in `_mean` | normalisation | 122 (all VEML3328) | **fixed** (rounded, regenerated) |
| 3 | AS7341 very-low-t_int setting dependence | normalisation | 41 | **mitigated** (excluded from comparisons) |
| 4 | Zero values in `_mean` (notable) | zero values | 118 (all AS7341) | documented |
| 5 | Zero values in `_mean` (expected) | zero values | 138 (77 AS7341, 61 VEML3328) | expected physics |
| 6 | Raw all-zero rows | zero values | 3 (AS7341) | at excluded 10 ms settings |

---

## 1. Saturation — none

No raw reading reaches 65535 (16-bit full scale) in any of the 264 datasets. Highest observed values:

| Dataset | Channel | Max raw | % of full scale |
|---|---|---|---|
| `AS7341_011_1_RED_1` | Ch7 | 2169 | 3.3 % |
| `AS7341_011_2_RED_1` | Ch7 | 2168 | 3.3 % |
| `AS7341_011_0_RED_1` | Ch7 | 2168 | 3.3 % |
| `VEML3328_000_2_BLUE_1` | Clear | 27453 | 41.9 % |
| `VEML3328_000_1_BLUE_1` | Clear | 25271 | 38.6 % |
| `VEML3328_100_1_BLUE_1` | Clear | 24539 | 37.5 % |

No dataset exceeds 50 % of full scale; no saturation flags raised (est. counts in `_mean` also all < 65535 — impossible-normalisation check: 0 cells).

## 2. Normalisation issues

### 2a. "999999" float artifacts — 122 VEML3328 datasets (fixed)

The values seen as `999999` in `_mean` are IEEE-754 float-representation tails produced by the normalisation division (e.g. `787.9999999999999`, `13385.999999999998`) — not real 999999 readings. No literal 999999 or out-of-range value exists in any raw file. 479 affected cells across 122 of 132 VEML3328 datasets (AS7341 unaffected: its divisions happen to land on clean floats).

**Fixed in `process_isv.py`:** outputs rounded to 6 dp (kills the tails), plus guards that drop out-of-range raw rows (any future genuine error codes like 999999 are excluded from means and warned about) and reject unknown Gain/DGain register codes. All 264 `_mean` files regenerated — verified clean (0 cells matching `9{5,}`).

Affected datasets (10 clean datasets not listed): all `*_mean` files of these units except `000_0_IR_1`, `000_0_WARM_WHITE_10`, `000_1_IR_1`, `000_1_IR_10`, `000_1_RED_4`, `000_1_WARM_WHITE_10`, `000_2_IR_1`, `100_0_IR_1`, `100_2_IR_10`, `100_2_WARM_WHITE_7`:

- **000_0 (20):** BLUE_1/4/7/10, COOL_WHITE_1/4/7/10, GREEN_1/4/7/10, IR_10, RED_1/4/7/10, WARM_WHITE_1/4/7
- **000_1 (18):** BLUE_1/4/7/10, COOL_WHITE_1/4/7/10, GREEN_1/4/7/10, RED_1/7/10, WARM_WHITE_1/4/7
- **000_2 (21):** BLUE_1/4/7/10, COOL_WHITE_1/4/7/10, GREEN_1/4/7/10, IR_10, RED_1/4/7/10, WARM_WHITE_1/4/7/10
- **100_0 (21):** BLUE_1/4/7/10, COOL_WHITE_1/4/7/10, GREEN_1/4/7/10, IR_10, RED_1/4/7/10, WARM_WHITE_1/4/7/10
- **100_1 (22):** all 22 datasets
- **100_2 (20):** BLUE_1/4/7/10, COOL_WHITE_1/4/7/10, GREEN_1/4/7/10, IR_1, RED_1/4/7/10, WARM_WHITE_1/4/10

### 2b. AS7341 very-low-t_int setting dependence — 41 datasets (mitigated)

The two lowest AS7341 settings (`5/599`, `11/299`, both t_int = 10 ms) deviate systematically from the ≥ 50 ms settings: pooled median % deviation from the across-setting mean is −10.6 % / −12.2 % at 10 ms vs −3.0…+3.7 % at ≥ 50 ms. 41 datasets have a median 10 ms deviation worse than −25 % (many at −100 %: channels read zero at 10 ms while longer settings see signal).

**Mitigation:** `compare_isv.py` now excludes all AS7341 rows with t_int < 50 ms (2640 rows) from every comparison; `_mean` files keep the rows (raw record unchanged). Excluded settings are the same two flagged by the zero-value analysis below.

Datasets (median 10 ms deviation < −25 %):

- **000_0 (20):** BLUE_1/4/7/10, COOL_WHITE_4/10, GREEN_1/4/7/10, IR_1/10, RED_1/4/7/10, WARM_WHITE_1/4/7/10
- **000_2 (10):** COOL_WHITE_4/7/10, GREEN_1/4/10, IR_10, WARM_WHITE_1/4/10
- **011_0 (5):** IR_1/10, WARM_WHITE_4/7/10
- **011_2 (6):** GREEN_10, IR_1/10, WARM_WHITE_4/7/10

(Full names in `data_quality_isv.csv`, column `median_dev_10ms_pct`.)

## 3. Zero values

627 (dataset, channel) pairs with zero values in `_mean`, across 193 datasets.

### 3a. Notable zeros — 118 datasets / 411 pairs (all AS7341)

Channels reading zero at one or more settings where the light *should* produce signal. Almost all occur at the short integration times only (settings `5/599`, `11/299` = 10 ms, and `29/599`, `59/299` = 50 ms) — quantisation at low counts. These are the same datasets flagged in 2b; the 10 ms rows are excluded from comparisons.

Per unit (channel, zero in n/10 settings — detail per dataset in CSV):

- **000_0 (20 datasets):** Ch1–Ch8 affected; e.g. `RED_10`: Ch1/2/3/5 zero in 6/10 settings, `WARM_WHITE_10`: Ch1/2/3 zero in 6/10
- **000_1 (19):** mainly Ch7 (BLUE/GREEN) and Ch3 (RED/WARM_WHITE, up to 6/10)
- **000_2 (19):** mainly Ch2/Ch3/Ch7 (GREEN/RED, up to 6/10)
- **011_0 (20):** Ch2/Ch3/Ch4/Ch8 (RED/GREEN/WARM_WHITE, up to 6/10)
- **011_1 (20):** mainly Ch3/Ch7 (RED, up to 6/10)
- **011_2 (20):** Ch1/Ch2/Ch3/Ch5 (RED/WARM_WHITE, up to 6/10)

### 3b. Expected zeros — 138 datasets / 216 pairs (77 AS7341, 61 VEML3328)

Physical, not faults: NIR reading 0 under visible light, visible channels reading 0 under IR. Full list in CSV (column `zero_channels_expected`).

- 4 channel×dataset combos are zero in **all** settings: `VEML3328_000_0_IR_10` Red, Green, Blue, Clear (visible channels under IR — expected).

### 3c. Raw all-zero rows — 3 datasets (AS7341)

Entire rows where every channel reads 0, all at the excluded 10 ms settings:

| Dataset | Rows | Settings |
|---|---|---|
| `AS7341_000_0_WARM_WHITE_10` | 5 | 5/599 (3), 11/299 (2) |
| `AS7341_000_0_WARM_WHITE_7` | 7 | 5/599 (4), 11/299 (3) |
| `AS7341_000_2_WARM_WHITE_10` | 5 | 5/599 (3), 11/299 (2) |

These rows sit in raw captures taken 2026-10-26/11-02 and survive in `_mean` as zero means at 10 ms; both are excluded from comparisons with the 10 ms settings.

---

## Fixes applied (2026-11-13)

1. **`process_isv.py`** — outputs rounded to 6 dp (removes 999999-pattern float tails); out-of-range raw rows (e.g. genuine 999999 error codes) dropped from means with a warning; unknown Gain/DGain register codes raise instead of silently producing NaN. All `_mean` regenerated and verified clean. Script now auto-detects local vs Colab paths.
2. **`compare_isv.py`** — AS7341 settings with t_int < 50 ms (5/599, 11/299) excluded from all comparisons (2640 rows); output CSVs rounded to 6 dp for the same float-tail reason.
3. No raw data modified.
