# Process AS7341 Inter-Sensor Variability Data

## Reference
`G:\My Drive\Colab Notebooks\Data Clean-up and Preprocessing.ipynb`

## Input Data
`G:\My Drive\1. Masters\PAR_Measurement\7. Testing\Inter-sensor_Variability\AS7341\`
- Contains subfolders named by sensor address (e.g., `000_0`, `000_1`, `011_0`)
- Each address folder has a `raw/` subfolder with CSV files
- Each CSV contains up to 10 different ADC settings (ATIME/ASTEP combinations) as rows

## Task
Write a Python script that:
1. Reads all CSVs from each address's `raw/` folder
2. Groups rows by ATIME/ASTEP combination within each file
3. Computes the mean sensor value (Ch1–Ch8, Clear, NIR) for each ADC setting
4. Normalizes each mean by integration time t_int = 2.78e-6 × (ATIME+1) × (ASTEP+1) and Gain, as in the notebook
5. Saves one processed CSV per input file into the corresponding address folder (e.g., `000_0/`)

## Output
- Script saved as a `.py` file in `G:\My Drive\1. Masters\PAR_Measurement\7. Testing\Inter-sensor_Variability\AS7341\`
- One output CSV per input CSV, saved in the address folder

## Notes
- All data in subfolders should be processed
- Normalise the response (divide by t_int × Gain)
- One CSV output per existing input CSV
