import tkinter as tk
from tkinter import ttk, messagebox
from serial import Serial, SerialException
import csv
import time
from threading import Thread

# UART Configuration
SERIAL_PORT = "COM7"
BAUDRATE = 9600

# Initialize serial connection
def init_serial():
    try:
        ser = Serial(SERIAL_PORT, BAUDRATE, timeout=1)
        return ser
    except SerialException as e:
        messagebox.showerror("Serial Error", f"Could not open {SERIAL_PORT}: {e}")
        return None

ser = init_serial()
logging_active = False
first_command_sent = False
log_filename = ""

# GUI Setup
root = tk.Tk()
root.title("UART Controller")

# Frame for Controls
control_frame = ttk.LabelFrame(root, text="RGB LED Controller")
control_frame.grid(row=0, column=0, padx=10, pady=10, sticky="nsew")

def update_color_preview():
    color = f"#{r_var.get():02x}{g_var.get():02x}{b_var.get():02x}"
    color_preview.config(bg=color)

def send_command():
    global first_command_sent, log_filename
    if ser is None:
        return
    
    command = f"{r_var.get()},{g_var.get()},{b_var.get()},{brightness_var.get()},{mode_var.get()},{led_pos_var.get() if mode_var.get() == 1 else -1}\n"
    ser.write(command.encode())
    timestamp = time.strftime("%Y%m%d_%H%M%S")
    auto_filename = f"RGB_{r_var.get()}_{g_var.get()}_{b_var.get()}_{brightness_var.get()}_{mode_var.get()}_{timestamp}.csv"
    filename_var.set(auto_filename)

    if not first_command_sent:
        log_toggle_btn.config(state=tk.NORMAL)
        first_command_sent = True

# RGB Controls
r_var, g_var, b_var = tk.IntVar(value=0), tk.IntVar(value=0), tk.IntVar(value=0)
brightness_var = tk.IntVar(value=100)
mode_var = tk.IntVar(value=0)
led_pos_var = tk.IntVar(value=0)

for idx, (text, var, max_val) in enumerate(zip(["Red", "Green", "Blue", "Brightness"], [r_var, g_var, b_var, brightness_var], [255, 255, 255, 100])):
    ttk.Label(control_frame, text=text).grid(row=idx, column=0, padx=5, pady=2)
    scale = ttk.Scale(control_frame, from_=0, to=max_val, variable=var, orient="horizontal", command=lambda _, v=var: v.set(int(v.get())))
    scale.grid(row=idx, column=1, padx=5, pady=2)
    entry = ttk.Entry(control_frame, textvariable=var, width=5)
    entry.grid(row=idx, column=2, padx=5, pady=2)
    var.trace_add("write", lambda *args: update_color_preview())

# Color Preview
color_preview = tk.Label(control_frame, text="", width=10, height=5, relief="groove")
color_preview.grid(row=0, column=3, rowspan=4, padx=10, pady=5)

# Mode Selection
mode_frame = ttk.LabelFrame(root, text="Mode Selection")
mode_frame.grid(row=1, column=0, padx=10, pady=10, sticky="nsew")

ttk.Label(mode_frame, text="Mode:").grid(row=0, column=0, padx=5, pady=2)
ttk.Radiobutton(mode_frame, text="All LEDs On", variable=mode_var, value=0).grid(row=0, column=1, padx=5, pady=2)
ttk.Radiobutton(mode_frame, text="Single LED On", variable=mode_var, value=1).grid(row=0, column=2, padx=5, pady=2)

led_pos_label = ttk.Label(mode_frame, text="LED Position:")
led_pos_entry = ttk.Entry(mode_frame, textvariable=led_pos_var, width=5)

def update_led_position():
    if mode_var.get() == 1:
        led_pos_label.grid(row=1, column=0, padx=5, pady=2)
        led_pos_entry.grid(row=1, column=1, padx=5, pady=2)
    else:
        led_pos_label.grid_forget()
        led_pos_entry.grid_forget()
mode_var.trace_add("write", lambda *args: update_led_position())

# Send Button
send_btn = ttk.Button(root, text="Send Command", command=send_command)
send_btn.grid(row=2, column=0, pady=5)

# Logging Controls
log_frame = ttk.LabelFrame(root, text="Data Logging")
log_frame.grid(row=3, column=0, padx=10, pady=10, sticky="nsew")

filename_var = tk.StringVar()
ttk.Label(log_frame, text="Filename:").grid(row=0, column=0, padx=5, pady=2)
ttk.Entry(log_frame, textvariable=filename_var, width=50).grid(row=0, column=1, padx=5, pady=2)

log_text = tk.Text(log_frame, height=10, width=50)
log_text.grid(row=1, column=0, columnspan=2, padx=5, pady=5)

log_toggle_btn = ttk.Button(log_frame, text="Start Logging", state=tk.DISABLED)

def toggle_logging():
    global logging_active
    if logging_active:
        logging_active = False
        log_toggle_btn.config(text="Start Logging")
    else:
        logging_active = True
        Thread(target=log_data, daemon=True).start()
        log_toggle_btn.config(text="Stop Logging")

def log_data():
    global logging_active
    with open(filename_var.get(), 'w', newline='') as file:
        writer = csv.writer(file)
        while logging_active:
            if ser.in_waiting:
                data = ser.readline().decode().strip()
                writer.writerow(data.split(","))
                log_text.insert(tk.END, data + "\n")
                log_text.yview(tk.END)

log_toggle_btn.config(command=toggle_logging)
log_toggle_btn.grid(row=2, column=0, columnspan=2, padx=5, pady=5)

root.mainloop()
