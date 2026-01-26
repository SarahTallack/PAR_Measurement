import math

Vcc = 3.3
Cb_max = 400e-12
Cio_TCA = 28e-12
tr = 1000e-9
tf = 300e-9
Vol = 0.4
Iol = 6e-3

Rp_max = tr/(0.84723*Cio_TCA*8)
Rp_min = (Vcc - Vol)/Iol
print("Rp_max = ", Rp_max)
print("Rp_min = ", Rp_min)