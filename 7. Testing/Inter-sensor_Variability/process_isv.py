# Inter-sensor variability processing — AS7341 & VEML3328
# Mean channel counts per ADC / integration-time setting, normalised by
# integration time x gain (as in "Data Clean-up and Preprocessing.ipynb").
# One output CSV per input CSV, saved in the unit folder (next to raw/).

import pandas as pd
from pathlib import Path

# ---- Global vars ----
AS7341_all_data_cols = ["Ch1", "Ch2", "Ch3", "Ch4", "Ch5", "Ch6", "Ch7", "Ch8", "Clear", "NIR"]
VEML3328_all_data_cols = ["Red", "Green", "Blue", "Clear", "NIR"]

t_int_dict = {0: 50e-3,
              1: 100e-3,
              2: 200e-3,
              3: 400e-3}
# The VEML3328 CSVs store gain settings as register codes, so convert to multipliers
gain_dict = {3: 0.5, 0: 1, 1: 2, 2: 4}   # GAIN: (1:1)=x1/2 (0:0)=x1 (0:1)=x2 (1:0)=x4
dgain_dict = {0: 1, 1: 2, 2: 4}          # DG:   (0:0)=x1 (0:1)=x2 (1:0)=x4

# ---- AS7341 ----
LOCAL_BASE = Path(r"G:\My Drive\1. Masters\PAR_Measurement\7. Testing\Inter-sensor_Variability\AS7341")
COLAB_BASE = Path(r"/content/drive/MyDrive/1. Masters/PAR_Measurement/7. Testing/Inter-sensor_Variability/AS7341")
BASE_DIR = COLAB_BASE if COLAB_BASE.exists() else LOCAL_BASE

for address_dir in sorted(BASE_DIR.iterdir()):
    if not address_dir.is_dir():
        continue
    raw_dir = address_dir / "raw"
    if not raw_dir.exists():
        continue

    for csv_path in sorted(raw_dir.glob("*.csv")):
        df = pd.read_csv(csv_path)

        # Guard: drop rows with out-of-range readings (sensor error codes, e.g. 999999)
        vals = df[AS7341_all_data_cols]
        bad = ((vals < 0) | (vals > 65535)).any(axis=1)
        if bad.any():
            print(f"  warning: dropped {int(bad.sum())} out-of-range row(s) in {csv_path.name}")
            df = df[~bad]

        # Mean channel counts per ADC setting (ATIME + ASTEP)
        grouped = df.groupby(["ATIME", "ASTEP"], as_index=False)[AS7341_all_data_cols + ["Gain"]].mean()

        # Normalise each setting by integration time and gain
        for idx, row in grouped.iterrows():
            t_int = 2.78e-6 * (row["ATIME"] + 1) * (row["ASTEP"] + 1)
            divisor = t_int * row["Gain"]
            grouped.loc[idx, AS7341_all_data_cols] = grouped.loc[idx, AS7341_all_data_cols] / divisor

        # Output name: input name without the timestamp (last two _-separated tokens), + _mean
        # Round to 6 dp: removes float-representation tails (e.g. 787.9999999999999 -> 788.0)
        out_path = address_dir / ("_".join(csv_path.stem.split("_")[:-2]) + "_mean.csv")
        grouped.round(6).to_csv(out_path, index=False)
        print(f"Processed: {csv_path.name} -> {out_path.name}")

# ---- VEML3328 ----
LOCAL_BASE = Path(r"G:\My Drive\1. Masters\PAR_Measurement\7. Testing\Inter-sensor_Variability\VEML3328")
COLAB_BASE = Path(r"/content/drive/MyDrive/1. Masters/PAR_Measurement/7. Testing/Inter-sensor_Variability/VEML3328")
BASE_DIR = COLAB_BASE if COLAB_BASE.exists() else LOCAL_BASE

for address_dir in sorted(BASE_DIR.iterdir()):
    if not address_dir.is_dir():
        continue
    raw_dir = address_dir / "raw"
    if not raw_dir.exists():
        continue

    for csv_path in sorted(raw_dir.glob("*.csv")):
        df = pd.read_csv(csv_path)

        # Guard: drop rows with out-of-range readings (sensor error codes, e.g. 999999)
        vals = df[VEML3328_all_data_cols]
        bad = ((vals < 0) | (vals > 65535)).any(axis=1)
        if bad.any():
            print(f"  warning: dropped {int(bad.sum())} out-of-range row(s) in {csv_path.name}")
            df = df[~bad]

        # Gain / DGain are stored as register codes in these files; convert to multipliers
        for col, lut in [("Gain", gain_dict), ("DGain", dgain_dict)]:
            unknown = ~df[col].isin(lut)
            if unknown.any():
                raise ValueError(f"{csv_path.name}: unknown {col} code(s): {sorted(set(df.loc[unknown, col]))}")
            df[col] = df[col].map(lut)

        # Mean channel counts per integration-time setting
        grouped = df.groupby(["Int_Time"], as_index=False)[VEML3328_all_data_cols + ["Gain", "DGain"]].mean()

        # Normalise each setting by integration time and gain
        for idx, row in grouped.iterrows():
            t_int = t_int_dict[int(row["Int_Time"])]
            divisor = t_int * row["Gain"] * row["DGain"]
            grouped.loc[idx, VEML3328_all_data_cols] = grouped.loc[idx, VEML3328_all_data_cols] / divisor

        # Output name: input name without the timestamp (last two _-separated tokens), + _mean
        # Round to 6 dp: removes float-representation tails (e.g. 787.9999999999999 -> 788.0)
        out_path = address_dir / ("_".join(csv_path.stem.split("_")[:-2]) + "_mean.csv")
        grouped.round(6).to_csv(out_path, index=False)
        print(f"Processed: {csv_path.name} -> {out_path.name}")
