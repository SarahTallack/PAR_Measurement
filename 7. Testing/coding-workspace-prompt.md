# Workspace Prompt & Background — PAR Sensor Data Processing

## Project Goal
Process and analyse sensor data from low-cost multi-spectral sensors to derive PAR (Photosynthetically Active Radiation) values, validated against a Biospherical Instruments reference PAR sensor and a SpectraRad spectroradiometer.

## Workspace Layout
- `G:\My Drive\Colab Notebooks` — Jupyter notebooks (Python) with prior analysis
- `G:\My Drive\1. Masters\PAR_Measurement\3. Writing and Research Outputs\MSc_Thesis_PAR` — thesis writing outputs
- `G:\My Drive\1. Masters\PAR_Measurement\7. Testing` — testing and coding workspace

## Sensors Characterised
- **AS7341** — 8-channel spectral (Ch1–Ch8 + Clear + NIR)
- **AS7343** — 11-channel spectral (f1–f8 + Clear + NIR; note fy/f5 column swap)
- **VEML3328** — RGB + Clear
- **Biospherical Instruments PAR sensor** — reference (calibration factor 9.936 V/(µE/cm²/s))
- **SpectraRad** — reference spectroradiometer (350–1050 nm)

## Test Conditions
- Colours: BLUE, GREEN, RED, WHITE, IR, COOL, WARM, INCANDESCENT (Jan 2026 set uses WARM_WHITE, COOL_WHITE)
- Brightness: 30, 80, 100 (+ "ALL" for some)
- Angles: 0–180° in 10° steps (X and Y orientations)
- Resistor locations: 1–10

## Key Processing Steps
1. Read raw CSVs per sensor/colour/brightness
2. Compute per-channel means
3. Normalise spectral channels by a colour-reference channel
4. Smooth SpectraRad data (Savitzky-Golay)
5. Plot spectral response curves and angular response
6. Extract PAR values from reference sensor voltage

## Tech Stack
Python, pandas, numpy, matplotlib, scipy (savgol_filter), scikit-learn (regression models for PAR prediction)

## In Progress
Building ML models (Linear/Ridge/RandomForest regression, PolynomialFeatures) to predict PAR from sensor channel outputs; cross-validation and R²/MSE evaluation.

## Conventions
- Data paths are Google Drive mounted at `/content/drive/MyDrive/...`
- Variables prefixed by sensor name (e.g., `AS7341_means`, `VEML3328_normalised`)
- Dictionaries keyed by `(colour, brightness)` tuples
- Save flags (`*_save`) gate figure output
- Notebook runs in Google Colab