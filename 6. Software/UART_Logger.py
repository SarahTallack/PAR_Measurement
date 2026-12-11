import os
import tkinter as tk
from tkinter import ttk, messagebox, filedialog
from serial import Serial, SerialException
import serial.tools.list_ports
import csv
import time
from threading import Thread

# Global variables for connection details
serial_port = "COM3"  # Default serial port
baudrate = 115200       # Default baudrate

MAX_ROWS = 50   # stop logging after this many rows (set to None to disable)

try:
    import winsound          # Windows only
    def beep():
        winsound.Beep(1000, 500)   # 1000 Hz for 500 ms
except ImportError:
    def beep():
        print("\a", end="", flush=True)   # terminal bell fallback

ser = None
serial_connected = False
logging_active = False


def get_available_ports():
    """Get a list of available serial ports."""
    return [port.device for port in serial.tools.list_ports.comports()]


def set_default_port():
    """Set default port to COM3 if available."""
    available_ports = get_available_ports()
    if "COM3" in available_ports:
        return "COM3"
    elif available_ports:
        return available_ports[0]
    else:
        return None


def toggle_serial_connection():
    global ser, serial_connected, serial_port, baudrate

    if serial_connected:
        # Stop logging first so the logging thread isn't reading a closed port
        stop_logging()
        ser.close()
        serial_connected = False
        connect_btn.config(text="Connect")
        status_label.config(text="Status: Disconnected", foreground="red")
        log_toggle_btn.config(state=tk.DISABLED)
    else:
        try:
            ser = Serial(serial_port, baudrate, timeout=1)
            serial_connected = True
            connect_btn.config(text="Disconnect")
            status_label.config(text="Status: Connected", foreground="green")
            # Logging is available as soon as we are connected
            log_toggle_btn.config(state=tk.NORMAL)
        except SerialException as e:
            messagebox.showerror("Serial Error", f"Could not open {serial_port}: {e}")
            serial_connected = False


def update_color_preview():
    color = f"#{r_var.get():02x}{g_var.get():02x}{b_var.get():02x}"
    color_preview.config(bg=color)


def send_command():
    if not serial_connected or ser is None:
        messagebox.showwarning("Serial Warning", "Serial port is not connected!")
        return

    command = f"{r_var.get()},{g_var.get()},{b_var.get()},{brightness_var.get()},{mode_var.get()},{led_pos_var.get() if mode_var.get() == 1 else -1}\n"
    ser.write(command.encode())
    update_filename()

def send_sensor_command():
    """Send START, STOP, or CH0-CH7 to the sensor."""
    if not serial_connected or ser is None:
        messagebox.showwarning(
            "Serial Warning", "Serial port is not connected!"
        )
        return

    cmd = command_var.get()

    if not cmd:
        messagebox.showwarning(
            "Command Warning", "Please select a command!"
        )
        return

    # Append the selected line ending
    endings = {
        "None": "",
        "\\n": "\n",
        "\\r": "\r",
        "\\r\\n": "\r\n"
    }

    payload = cmd + endings.get(eol_var.get(), "\n")

    # Start logging BEFORE sending START
    if cmd == "START":
        start_logging()

    try:
        ser.write(payload.encode())
        ser.flush()

    except SerialException as e:
        messagebox.showerror(
            "Serial Error", f"Failed to send command: {e}"
        )

def update_led_position():
    if mode_var.get() == 1:
        led_pos_label.grid(row=1, column=0, padx=5, pady=2)
        led_pos_entry.grid(row=1, column=1, padx=5, pady=2)
    else:
        led_pos_label.grid_forget()
        led_pos_entry.grid_forget()


def update_filename(*args):
    """Generate filename dynamically based on test description and timestamp."""
    colour = ""
    timestamp = time.strftime("%Y%m%d_%H%M%S")
    test_name = testname_var.get().strip().replace(" ", "_")
    r_value = r_var.get()
    g_value = g_var.get()
    b_value = b_var.get()
    if r_value == 255 and g_value == 255 and b_value == 255:
        colour = "WHITE"
    elif r_value == 255:
        colour = "RED"
    elif g_value == 255:
        colour = "GREEN"
    elif b_value == 255:
        colour = "BLUE"
    brightness_value = brightness_var.get()
    sensor = sensor_var.get()

    parts = []
    if sensor:
        parts.append(sensor)
    if test_name:
        parts.append(test_name)
    if colour:
        parts.append(colour)

    parts.extend([str(brightness_value), timestamp])

    auto_filename = "_".join(parts) + ".csv"
    just_filename.set(auto_filename)

    if save_directory.get():
        auto_filename = os.path.join(save_directory.get(), auto_filename)

    filename_var.set(auto_filename)


def choose_save_directory():
    """Let user pick a folder for log saving."""
    folder_selected = filedialog.askdirectory()
    if folder_selected:
        save_directory.set(folder_selected)
        update_filename()


def start_logging():
    """Start the logging thread if it is not already running."""
    global logging_active
    if logging_active:
        return
    if not (serial_connected and ser and ser.is_open):
        messagebox.showwarning("Serial Warning", "Serial port is not connected!")
        return

    update_filename()          # fresh filename/timestamp for every log
    ser.reset_input_buffer()   # flush old data
    logging_active = True
    Thread(target=log_data, daemon=True).start()
    log_toggle_btn.config(text="Stop Logging")


def stop_logging():
    global logging_active
    logging_active = False
    log_toggle_btn.config(text="Start Logging")


def toggle_logging():
    if logging_active:
        stop_logging()
    else:
        start_logging()


def log_data():
    global logging_active
    row_counter = 0
    row_counter_var.set("Rows logged: 0")
    try:
        with open(filename_var.get(), 'w', newline='') as file:
            writer = csv.writer(file)
            sensor = sensor_var.get()
            header = None
            if sensor == "AS7341":
                header = ["Timestamp", "Ch1", "Ch2", "Ch3", "Ch4", "Ch5", "Ch6",
                          "Ch7", "Ch8", "Clear", "NIR", "ATIME", "ASTEP", "Gain"]
            elif sensor == "AS7343":
                header = ["Timestamp", "f1", "f2", "fz", "f3", "f4", "fy",
                          "f5", "fxl", "f6", "f7", "f8", "Clear", "NIR", "ATIME", "ASTEP", "Gain"]
            elif sensor == "VEML3328" or sensor == "VEML3328SL":
                header = ["Timestamp", "Red", "Green", "Blue", "Clear", "NIR", "Int_Time", "Gain", "DGain"]
            if header:
                writer.writerow(header)

            while logging_active:
                try:
                    if ser.in_waiting:
                        data = ser.readline().decode(errors="replace").strip()
                        if not data:
                            continue
                        row_counter += 1
                        timestamp = time.strftime("%Y-%m-%d %H:%M:%S")
                        writer.writerow([timestamp] + data.split(","))
                        file.flush()  # keep the file up to date on disk
                        log_text.insert(tk.END, f"{timestamp} - {data}\n")
                        log_text.yview(tk.END)
                        row_counter_var.set(f"Rows logged: {row_counter}")                        
                        row_counter_var.set(f"Rows logged: {row_counter}")
                        if MAX_ROWS and row_counter >= MAX_ROWS:
                            beep()
                            break          # leaves the while loop and stops logging
                    else:
                        time.sleep(0.005)  # avoid a 100% CPU busy-wait
                except (SerialException, OSError):
                    break
    except OSError as e:
        messagebox.showerror("File Error", f"Could not write log file:\n{e}")
    finally:
        logging_active = False
        log_toggle_btn.config(text="Start Logging")


first_command_sent = False
log_filename = ""

# GUI Setup
root = tk.Tk()
root.title("UART Controller")

# Serial connection frame
connection_frame = ttk.LabelFrame(root, text="Serial Connection")
connection_frame.grid(row=0, column=0, padx=10, pady=10, sticky="nsew")

ttk.Label(connection_frame, text="Serial Port:").grid(row=0, column=0, padx=5, pady=5)
serial_ports = get_available_ports()
serial_port_combobox = ttk.Combobox(connection_frame, values=serial_ports, state="readonly")
serial_port_combobox.set(serial_port)
serial_port_combobox.grid(row=0, column=1, padx=5, pady=5)

ttk.Label(connection_frame, text="Baudrate:").grid(row=0, column=2, padx=5, pady=5)
baudrate_combobox = ttk.Combobox(connection_frame, values=[4800, 9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600], state="readonly")
baudrate_combobox.set(baudrate)
baudrate_combobox.grid(row=0, column=3, padx=5, pady=5)


def update_serial_settings(event=None):
    global serial_port, baudrate
    serial_port = serial_port_combobox.get()
    baudrate = int(baudrate_combobox.get())


serial_port_combobox.bind("<<ComboboxSelected>>", update_serial_settings)
baudrate_combobox.bind("<<ComboboxSelected>>", update_serial_settings)

connect_btn = ttk.Button(connection_frame, text="Connect", command=toggle_serial_connection)
connect_btn.grid(row=2, column=0, columnspan=2, padx=5, pady=5)

status_label = ttk.Label(connection_frame, text="Status: Disconnected", foreground="red")
status_label.grid(row=2, column=2, columnspan=2, padx=5, pady=5)

# RGB controls
control_frame = ttk.LabelFrame(root, text="RGB LED Controller")
control_frame.grid(row=1, column=0, padx=10, pady=10, sticky="nsew")

r_var, g_var, b_var = tk.IntVar(value=0), tk.IntVar(value=0), tk.IntVar(value=0)
brightness_var = tk.IntVar(value=100)
mode_var = tk.IntVar(value=0)
led_pos_var = tk.IntVar(value=13)

for idx, (text, var) in enumerate(zip(["Red", "Green", "Blue"], [r_var, g_var, b_var])):
    ttk.Label(control_frame, text=text).grid(row=idx, column=0, padx=5, pady=2)
    rb0 = ttk.Radiobutton(control_frame, text="0", variable=var, value=0, command=lambda: update_color_preview())
    rb255 = ttk.Radiobutton(control_frame, text="255", variable=var, value=255, command=lambda: update_color_preview())
    rb0.grid(row=idx, column=1, padx=5, pady=2, sticky="w")
    rb255.grid(row=idx, column=2, padx=5, pady=2, sticky="w")

# Brightness as a dropdown
ttk.Label(control_frame, text="Brightness").grid(row=3, column=0, padx=5, pady=2)
brightness_values = [i for i in range(0, 11, 1)]
brightness_combo = ttk.Combobox(
    control_frame,
    textvariable=brightness_var,
    values=brightness_values,
    state="readonly",
    width=5
)
brightness_combo.grid(row=3, column=1, padx=5, pady=2)
brightness_combo.bind("<<ComboboxSelected>>", lambda e: update_color_preview())

color_preview = tk.Label(control_frame, text="", width=10, height=5, relief="groove")
color_preview.grid(row=0, column=3, rowspan=4, padx=10, pady=5)

# Mode selection
mode_frame = ttk.LabelFrame(root, text="Mode Selection")
mode_frame.grid(row=2, column=0, padx=10, pady=10, sticky="nsew")

ttk.Label(mode_frame, text="Mode:").grid(row=0, column=0, padx=5, pady=2)
ttk.Radiobutton(mode_frame, text="All LEDs On", variable=mode_var, value=0).grid(row=0, column=1, padx=5, pady=2)
ttk.Radiobutton(mode_frame, text="Single LED On", variable=mode_var, value=1).grid(row=0, column=2, padx=5, pady=2)

led_pos_label = ttk.Label(mode_frame, text="LED Position:")
led_pos_entry = ttk.Entry(mode_frame, textvariable=led_pos_var, width=5)

mode_var.trace_add("write", lambda *args: update_led_position())

# Send button
send_btn = ttk.Button(root, text="Send Command", command=send_command)
send_btn.grid(row=3, column=0, pady=5)

# Sensor Control GUI
sensor_ctrl_frame = ttk.LabelFrame(root, text="Sensor Control")
sensor_ctrl_frame.grid(
    row=4, column=0, padx=10, pady=10, sticky="nsew"
)

command_var = tk.StringVar(value="START")
eol_var = tk.StringVar(value="\\n")

# Command selection
ttk.Label(sensor_ctrl_frame, text="Command:").grid(
    row=0, column=0, padx=5, pady=2
)

ttk.Combobox(
    sensor_ctrl_frame,
    textvariable=command_var,
    values=["START", "STOP"] + [f"CH{i}" for i in range(8)],
    state="readonly",
    width=10
).grid(row=0, column=1, padx=5, pady=2)

# Line ending selection
ttk.Label(sensor_ctrl_frame, text="Line ending:").grid(
    row=0, column=2, padx=5, pady=2
)

ttk.Combobox(
    sensor_ctrl_frame,
    textvariable=eol_var,
    values=["None", "\\n", "\\r", "\\r\\n"],
    state="readonly",
    width=6
).grid(row=0, column=3, padx=5, pady=2)

# Send button
ttk.Button(
    sensor_ctrl_frame,
    text="Send Command",
    command=send_sensor_command
).grid(row=0, column=4, padx=10, pady=2)

# Logging controls (ONE frame only)
log_frame = ttk.LabelFrame(root, text="Data Logging")
log_frame.grid(row=5, column=0, padx=10, pady=10, sticky="nsew")

testname_var = tk.StringVar()
ttk.Label(log_frame, text="Test description:").grid(row=0, column=0, padx=5, pady=2)
ttk.Entry(log_frame, textvariable=testname_var, width=50).grid(row=0, column=1, padx=5, pady=2)
testname_var.trace_add("write", update_filename)

# Sensor selection
sensor_var = tk.StringVar(value="")
sensor_frame = ttk.LabelFrame(log_frame, text="Sensor Selection")
sensor_frame.grid(row=1, column=0, columnspan=2, padx=5, pady=5, sticky="nsew")
sensors = ["AS7341", "AS7343", "VEML3328", "VEML3328SL"]
for idx, sensor in enumerate(sensors):
    ttk.Radiobutton(sensor_frame, text=sensor, variable=sensor_var, value=sensor,
                    command=update_filename).grid(row=1, column=idx, padx=5, pady=2)

ttk.Radiobutton(sensor_frame, text="None", variable=sensor_var, value="",
                command=update_filename).grid(row=1, column=len(sensors), padx=5, pady=2)

filename_var = tk.StringVar()
just_filename = tk.StringVar()
ttk.Label(log_frame, text="Filename:").grid(row=2, column=0, padx=5, pady=2)
ttk.Entry(log_frame, textvariable=just_filename, width=50, state="readonly").grid(row=2, column=1, padx=5, pady=2)

# Save location
save_directory = tk.StringVar(value="")
ttk.Label(log_frame, text="Save Location:").grid(row=3, column=0, padx=5, pady=2)
ttk.Entry(log_frame, textvariable=save_directory, width=40, state="readonly").grid(row=3, column=1, padx=5, pady=2)
ttk.Button(log_frame, text="Browse", command=choose_save_directory).grid(row=3, column=2, padx=5, pady=2)

log_text = tk.Text(log_frame, height=10, width=50)
log_text.grid(row=4, column=0, columnspan=3, padx=5, pady=5)

# Disabled until a serial connection exists; enabled in toggle_serial_connection()
log_toggle_btn = ttk.Button(log_frame, text="Start Logging", state=tk.DISABLED, command=toggle_logging)
log_toggle_btn.grid(row=5, column=1, columnspan=2, padx=5, pady=5)

row_counter_var = tk.StringVar(value="Rows logged: 0")
row_counter_label = ttk.Label(log_frame, textvariable=row_counter_var)
row_counter_label.grid(row=5, column=0, columnspan=1, padx=5, pady=5)

update_filename()  # so the filename field is populated from the start

root.mainloop()