#! /usr/bin/env python3

print('Calc SIDH / SIDL from high word of XID, -1 = exit')

while True:
    val = int(input("CAN-ID (hex)?  "), 16)
    if val < 0:
        break
    nval = ((val & 0x1FFC) << 3) + 8 + (val & 3)
    print('SIDH / SIDL ', "{0:x}".format(nval), ',  ', "{0:b}".format(nval), '\n')
