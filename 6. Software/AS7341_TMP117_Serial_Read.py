import serial
import csv
import re

# Configuration
SERIAL_PORT = "COM4"  # Update with your UART port
BAUD_RATE = 9600
CSV_FILE = "sensor_data.csv"

# Open serial port
ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)

# Open CSV file for writing
with open(CSV_FILE, mode='w', newline='') as file:
    csv_writer = csv.writer(file)

    # Write CSV Header
    csv_writer.writerow([
        "Channel", 
        "AS7341_CH1", "AS7341_CH2", "AS7341_CH3", "AS7341_CH4", 
        "AS7341_CH5", "AS7341_CH6", "AS7341_CH7", "AS7341_CH8", 
        "AS7341_CLEAR", "AS7341_NIR", "AS7341_t_int", "AS7341_Gain",
        "TMP117_Raw"
    ])

    print(f"Logging data from {SERIAL_PORT} to {CSV_FILE}... Press CTRL+C to stop.")

    try:
        while True:
            line = ser.readline().decode('utf-8', errors='ignore').strip()

            # Match Channel Output
            match = re.match(r'Channel (\d+): AS7341: (.+) TMP117: Raw: (0x[0-9A-Fa-f]+)', line)
            if match:
                channel = int(match.group(1))  # Convert Channel to integer
                as7341_data_str = match.group(2).strip()  # Get AS7341 Data as string
                tmp117_raw = match.group(3)  # Get TMP117 Raw Data

                # Convert spectral data string to a list of integers
                as7341_data_list = list(map(int, as7341_data_str.split(",")))

                # Print parsed data
                print(f"Channel {channel}: AS7341: {as7341_data_list} TMP117 Raw: {tmp117_raw}")

                # Write to CSV
                csv_writer.writerow([channel] + as7341_data_list + [tmp117_raw])

    except KeyboardInterrupt:
        print("\nLogging stopped. CSV file saved.")

    finally:
        ser.close()
