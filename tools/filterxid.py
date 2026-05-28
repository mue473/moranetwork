#! /usr/bin/env python3

print('Test high word of XID filter and mask')

filt = int(input("Filter (hex)?  "), 16)
mask = int(input("Mask (hex)?  "), 16)
mask &= ~0x1C

for id in range(256):
    val = ((id & 0x1FFC) << 3) + 8 + (id & 3)
    if ((val ^ filt) & mask) == 0:
        print('ID ', "{0:x}".format(id), '\n')
