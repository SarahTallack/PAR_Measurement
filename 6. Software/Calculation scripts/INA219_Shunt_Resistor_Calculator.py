import math

# INA219 Parameters
V_SHUNT = 40e-3 # constant
PGA_V_OS_DICT = {
  1 : 100e-6, # PGA = /1
  0.5 : 125e-6, # PGA = /2
  0.25 : 150e-6, # PGA = /4
  0.125 : 200e-6 # PGA = /8
}

# PGA set by user, ultimately doesn't effect V_SHUNT
PGA = 1/1 
V_OS_MAX = PGA_V_OS_DICT[PGA]

# User Parameters
I_LOAD_MIN = 30e-6
I_LOAD_MAX = 580e-6

R_SHUNT_MAX = V_SHUNT/I_LOAD_MAX
P_SHUNT_MAX = R_SHUNT_MAX*I_LOAD_MAX*I_LOAD_MAX

OFFSET_ERROR = V_OS_MAX/(500e-3*I_LOAD_MIN)

print("R_SHUNT = ", R_SHUNT_MAX)
print("P_SHUNT = ", P_SHUNT_MAX)
print("OFFSET_ERROR = ", OFFSET_ERROR)


