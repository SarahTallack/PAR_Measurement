import os
import tkinter as tk
from tkinter import ttk, messagebox, filedialog
from serial import Serial, SerialException
import serial.tools.list_ports
import csv
import time
from threading import Thread

# Global variables for connection details
serial_port = "COM7"  # Default serial port
baudrate = 115200       # Default baudrate

def get_available_ports():
    """Get a list of available serial ports."""
    return [port.device for port in serial.tools.list_ports.comports()]

def set_default_port():
    """Set default port to COM7 if available."""
    available_ports = get_available_ports()
    if "COM7" in available_ports:
        return "COM7"  # Set COM7 as default if available
    elif available_ports:
        return available_ports[0]  # Otherwise, select the first available port
    else:
        return None  # No available ports

def toggle_serial_connection():
    global ser, serial_connected, serial_port, baudrate

    if serial_connected:
        # Disconnect
        ser.close()
        serial_connected = False
        connect_btn.config(text="Connect")
        status_label.config(text="Status: Disconnected", foreground="red")
    else:
        # Try to connect with selected serial port and baudrate
        try:
            ser = Serial(serial_port, baudrate, timeout=1)
            serial_connected = True
            connect_btn.config(text="Disconnect")
            status_label.config(text="Status: Connected", foreground="green")
        except SerialException as e:
            messagebox.showerror("Serial Error", f"Could not open {serial_port}: {e}")
            serial_connected = False

def update_color_preview():
    color = f"#{r_var.get():02x}{g_var.get():02x}{b_var.get():02x}"
    color_preview.config(bg=color)

def send_command():
    global first_command_sent, log_filename
    if not serial_connected or ser is None:
        messagebox.showwarning("Serial Warning", "Serial port is not connected!")
        return
    
    command = f"{r_var.get()},{g_var.get()},{b_var.get()},{brightness_var.get()},{mode_var.get()},{led_pos_var.get() if mode_var.get() == 1 else -1}\n"
    ser.write(command.encode())
    update_filename()

    if not first_command_sent:
        log_toggle_btn.config(state=tk.NORMAL)
        first_command_sent = True

def update_led_position():
    if mode_var.get() == 1:
        led_pos_label.grid(row=1, column=0, padx=5, pady=2)
        led_pos_entry.grid(row=1, column=1, padx=5, pady=2)
    else:
        led_pos_label.grid_forget()
        led_pos_entry.grid_forget()

def update_filename(*args):
    """Generate filename dynamically based on test description and timestamp."""
    colour = 0
    timestamp = time.strftime("%Y%m%d_%H%M%S")
    test_name = testname_var.get().strip().replace(" ", "_")  # Remove spaces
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

    # Build filename parts
    parts = []
    if sensor:  # only include if user selected
        parts.append(sensor)
    if test_name:
        parts.append(test_name)
    if colour:
        parts.append(colour)
    
    parts.extend([str(brightness_value), timestamp])
    
    auto_filename = "_".join(parts) + ".csv"
    just_filename.set(auto_filename)

    # auto_filename = f"{test_name}_{r_value}_{g_value}_{b_value}_{brightness_value}_{timestamp}.csv" if test_name else f"log_{r_value}_{g_value}_{b_value}_{brightness_value}_{timestamp}.csv"

    # Prepend directory if s
    # et
    if save_directory.get():
        auto_filename = os.path.join(save_directory.get(), auto_filename)

    filename_var.set(auto_filename)
def choose_save_directory():
    """Let user pick a folder for log saving."""
    folder_selected = filedialog.askdirectory()
    if folder_selected:
        save_directory.set(folder_selected)  # Update directory
        update_filename()  # Regenerate filename with new path

def toggle_logging():
    global logging_active
    if logging_active:
        logging_active = False
        log_toggle_btn.config(text="Start Logging")
    else:
        if ser and ser.is_open:
            ser.reset_input_buffer()  # <-- flush old data
        logging_active = True
        Thread(target=log_data, daemon=True).start()
        log_toggle_btn.config(text="Stop Logging")

def log_data():
    global logging_active
    row_counter = 0  # initialize counter
    with open(filename_var.get(), 'w', newline='') as file:
        writer = csv.writer(file)
        # Write the header row
        sensor = sensor_var.get()
        header = 0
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
            if ser.in_waiting:
                data = ser.readline().decode().strip()
                row_counter += 1  # increment counter
                # Get the current timestamp
                timestamp = time.strftime("%Y-%m-%d %H:%M:%S")
                # Add the timestamp to the data
                data_with_timestamp = [timestamp] + data.split(",")
                # Write the data with timestamp
                writer.writerow(data_with_timestamp)
                # Update GUI text box
                log_text.insert(tk.END, f"{timestamp} - {data}\n")
                log_text.yview(tk.END)
                # Update the row counter label in the GUI
                row_counter_var.set(f"Rows logged: {row_counter}")


                


# Track connection status
serial_connected = False

logging_active = False
first_command_sent = False
log_filename = ""

# GUI Setup
root = tk.Tk()
root.title("UART Controller")

# Add connection button & status label to GUI
connection_frame = ttk.LabelFrame(root, text="Serial Connection")
connection_frame.grid(row=0, column=0, padx=10, pady=10, sticky="nsew")

# Serial Port Selection
ttk.Label(connection_frame, text="Serial Port:").grid(row=0, column=0, padx=5, pady=5)
serial_ports = get_available_ports()  # List of available serial ports
# serial_port = set_default_port()
serial_port_combobox = ttk.Combobox(connection_frame, values=serial_ports, state="readonly")
serial_port_combobox.set(serial_port)  # Set default to first available port
serial_port_combobox.grid(row=0, column=1, padx=5, pady=5)

# Baudrate Selection
ttk.Label(connection_frame, text="Baudrate:").grid(row=0, column=2, padx=5, pady=5)
baudrate_combobox = ttk.Combobox(connection_frame, values=[4800, 9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600], state="readonly")
baudrate_combobox.set(baudrate)  # Set default baudrate
baudrate_combobox.grid(row=0, column=3, padx=5, pady=5)

# Update the serial port and baudrate when the user changes the selection
def update_serial_settings(event=None):
    global serial_port, baudrate
    serial_port = serial_port_combobox.get()
    baudrate = int(baudrate_combobox.get())

# Bind change events
serial_port_combobox.bind("<<ComboboxSelected>>", update_serial_settings)
baudrate_combobox.bind("<<ComboboxSelected>>", update_serial_settings)

# Connect/Disconnect Button
connect_btn = ttk.Button(connection_frame, text="Connect", command=toggle_serial_connection)
connect_btn.grid(row=2, column=0, columnspan=2, padx=5, pady=5)

status_label = ttk.Label(connection_frame, text="Status: Disconnected", foreground="red")
status_label.grid(row=2, column=2, columnspan=2, padx=5, pady=5)

# Frame for Controls (RGB Controls moved down by 1 row)
control_frame = ttk.LabelFrame(root, text="RGB LED Controller")
control_frame.grid(row=1, column=0, padx=10, pady=10, sticky="nsew")

# RGB Controls
r_var, g_var, b_var = tk.IntVar(value=0), tk.IntVar(value=0), tk.IntVar(value=0)
brightness_var = tk.IntVar(value=100)
mode_var = tk.IntVar(value=0)
led_pos_var = tk.IntVar(value=13)

# OLD CODE FOR USING SCALE TO SELECT RGB VALUES
# for idx, (text, var, max_val) in enumerate(zip(["Red", "Green", "Blue", "Brightness"], [r_var, g_var, b_var, brightness_var], [255, 255, 255, 100])):
#     ttk.Label(control_frame, text=text).grid(row=idx, column=0, padx=5, pady=2)
#     scale = ttk.Scale(control_frame, from_=0, to=max_val, variable=var, orient="horizontal", command=lambda _, v=var: v.set(int(v.get())))
#     scale.grid(row=idx, column=1, padx=5, pady=2)
#     entry = ttk.Entry(control_frame, textvariable=var, width=5)
#     entry.grid(row=idx, column=2, padx=5, pady=2)
#     var.trace_add("write", lambda *args: update_color_preview())

# Red, Green, Blue radio buttons
for idx, (text, var) in enumerate(zip(["Red", "Green", "Blue"], [r_var, g_var, b_var])):
    ttk.Label(control_frame, text=text).grid(row=idx, column=0, padx=5, pady=2)
    rb0 = ttk.Radiobutton(control_frame, text="0", variable=var, value=0, command=lambda: update_color_preview())
    rb255 = ttk.Radiobutton(control_frame, text="255", variable=var, value=255, command=lambda: update_color_preview())
    rb0.grid(row=idx, column=1, padx=5, pady=2, sticky="w")
    rb255.grid(row=idx, column=2, padx=5, pady=2, sticky="w")

# # Brightness Scale Control
# ttk.Label(control_frame, text="Brightness").grid(row=3, column=0, padx=5, pady=2)
# scale = ttk.Scale(control_frame, from_=0, to=100, variable=brightness_var,
#                   orient="horizontal",
#                   command=lambda _, v=brightness_var: v.set(int(v.get())))
# scale.grid(row=3, column=1, padx=5, pady=2)
# entry = ttk.Entry(control_frame, textvariable=brightness_var, width=5)
# entry.grid(row=3, column=2, padx=5, pady=2)
# brightness_var.trace_add("write", lambda *args: update_color_preview())

# Brightness as a dropdown 
ttk.Label(control_frame, text="Brightness").grid(row=3, column=0, padx=5, pady=2)
# brightness_values = [i for i in range(0, 101, 10)]  # 0, 10, 20, ..., 100
brightness_values = [i for i in range(0, 11, 1)]
brightness_combo = ttk.Combobox(
    control_frame, 
    textvariable=brightness_var, 
    values=brightness_values, 
    state="readonly", 
    width=5
)
brightness_combo.grid(row=3, column=1, padx=5, pady=2)
# Update preview when brightness changes
brightness_combo.bind("<<ComboboxSelected>>", lambda e: update_color_preview())

# Color Preview
color_preview = tk.Label(control_frame, text="", width=10, height=5, relief="groove")
color_preview.grid(row=0, column=3, rowspan=4, padx=10, pady=5)

# Mode Selection
mode_frame = ttk.LabelFrame(root, text="Mode Selection")
mode_frame.grid(row=2, column=0, padx=10, pady=10, sticky="nsew")

ttk.Label(mode_frame, text="Mode:").grid(row=0, column=0, padx=5, pady=2)
ttk.Radiobutton(mode_frame, text="All LEDs On", variable=mode_var, value=0).grid(row=0, column=1, padx=5, pady=2)
ttk.Radiobutton(mode_frame, text="Single LED On", variable=mode_var, value=1).grid(row=0, column=2, padx=5, pady=2)

led_pos_label = ttk.Label(mode_frame, text="LED Position:")
led_pos_entry = ttk.Entry(mode_frame, textvariable=led_pos_var, width=5)

mode_var.trace_add("write", lambda *args: update_led_position())

# Send Button
send_btn = ttk.Button(root, text="Send Command", command=send_command)
send_btn.grid(row=3, column=0, pady=5)  # Changed row=3 here

# Logging Controls
log_frame = ttk.LabelFrame(root, text="Data Logging")
log_frame.grid(row=4, column=0, padx=10, pady=10, sticky="nsew")

testname_var = tk.StringVar()
ttk.Label(log_frame, text="Test description:").grid(row=0, column=0, padx=5, pady=2)
ttk.Entry(log_frame, textvariable=testname_var, width=50).grid(row=0, column=1, padx=5, pady=2)
testname_var.trace_add("write", update_filename)

# --- Sensor Selection ---
sensor_var = tk.StringVar(value="")  # empty means optional / not included
sensor_frame = ttk.LabelFrame(log_frame, text="Sensor Selection")
sensor_frame.grid(row=1, column=0, columnspan=2, padx=5, pady=5, sticky="nsew")
sensors = ["AS7341", "AS7343", "VEML3328", "VEML3328SL"]
for idx, sensor in enumerate(sensors):
    ttk.Radiobutton(sensor_frame, text=sensor, variable=sensor_var, value=sensor,
                    command=update_filename).grid(row=1, column=idx, padx=5, pady=2)

# Allow "no selection"
ttk.Radiobutton(sensor_frame, text="None", variable=sensor_var, value="",
                command=update_filename).grid(row=1, column=len(sensors), padx=5, pady=2)

filename_var = tk.StringVar()
just_filename = tk.StringVar()
ttk.Label(log_frame, text="Filename:").grid(row=2, column=0, padx=5, pady=2)
ttk.Entry(log_frame, textvariable=just_filename, width=50, state="readonly").grid(row=2, column=1, padx=5, pady=2)

# Save Location Controls
save_directory = tk.StringVar(value="")  # Default empty, uses current directory
ttk.Label(log_frame, text="Save Location:").grid(row=3, column=0, padx=5, pady=2)
ttk.Entry(log_frame, textvariable=save_directory, width=40, state="readonly").grid(row=3, column=1, padx=5, pady=2)
ttk.Button(log_frame, text="Browse", command=choose_save_directory).grid(row=3, column=2, padx=5, pady=2)

log_text = tk.Text(log_frame, height=10, width=50)
log_text.grid(row=4, column=0, columnspan=3, padx=5, pady=5)

log_toggle_btn = ttk.Button(log_frame, text="Start Logging", state=tk.DISABLED)
log_toggle_btn.config(command=toggle_logging)
log_toggle_btn.grid(row=5, column=1, columnspan=2, padx=5, pady=5)

row_counter_var = tk.StringVar(value="Rows logged: 0")
row_counter_label = ttk.Label(log_frame, textvariable=row_counter_var)
row_counter_label.grid(row=5, column=0, columnspan=1, padx=5, pady=5)


root.mainloop()

