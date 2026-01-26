from tkinter import *
from tkinter import ttk
import serial

root = Tk()

title = ttk.Label(text="RGB LED Control")
title.pack()
r_var = IntVar()
r_scale = ttk.Scale( root, from_=0, to=255, orient='horizontal', variable = r_var, command=lambda s:r_var.set('%0.0f' % float(s)))
r_scale.pack()
r_entry = ttk.Entry(root, textvariable = r_var)
r_entry.pack()
root.mainloop()
