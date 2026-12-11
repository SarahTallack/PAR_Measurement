# Coding Taste Profile — PAR Sensor Data Processing

## Language & Style
- Use Python with pandas, numpy, matplotlib, scipy, scikit-learn
- Prefer snake_case for variables and functions
- Prefix sensor-specific variables with sensor name (e.g., `AS7341_means`, `VEML3328_normalised`)
- Use tuples `(colour, brightness)` as dictionary keys
- Keep save flags (`*_save`) as booleans to gate figure/file output
- Use `Path` from pathlib for all file paths

## Data Conventions
- Read raw CSVs per sensor/colour/brightness combination
- Compute per-channel means with `df.mean(numeric_only=True)`
- Normalise spectral channels by a colour-reference channel (divisor per dataset)
- Smooth SpectraRad data with Savitzky-Golay (`savgol_filter`)
- Store results in dictionaries keyed by `(colour, brightness)`

## Plotting
- Use matplotlib with `plt.subplots()` for individual figures
- Set `mpl.rcParams['axes.prop_cycle']` for consistent colours
- Always label axes (Wavelength (nm), Normalised Response, Counts)
- Save figures at dpi=300 with `bbox_inches="tight"` when save flag is True
- Call `plt.close(fig)` after saving to free memory in loops

## ML / Modelling
- Use scikit-learn pipelines (StandardScaler + model)
- Evaluate with r2_score and mean_squared_error
- Use train_test_split and cross_val_score
- Prefer RandomForestRegressor and Ridge for PAR prediction

## Project Context
- Working in Google Colab with Drive mounted at `/content/drive/MyDrive/...`
- Data paths follow `/content/drive/MyDrive/1. Masters/Testing/<SensorName>_<Condition>/raw`
- Figures saved to `/content/drive/MyDrive/1. Masters/Testing/Figures/<SensorName>_<Condition>/`
- Reference sensors: Biospherical Instruments PAR (calibration factor 9.936), SpectraRad spectroradiometer