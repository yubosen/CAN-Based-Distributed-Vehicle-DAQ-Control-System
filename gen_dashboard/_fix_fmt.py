# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\stm32f4xx_it.c'
raw = open(p, 'rb').read()
try:
    t = raw.decode('utf-8')
    enc = 'utf-8'
except:
    t = raw.decode('gbk', errors='replace')
    enc = 'gbk'

old = 'debug_printf("\\r\\n[FAULT] HFSR=%08X CFSR=%08X BFAR=%08X MMFAR=%08X\\r\\n",'
new = 'debug_printf("\\r\\n[FAULT] HFSR=%x CFSR=%x BFAR=%x MMFAR=%x\\r\\n",'
assert old in t, 'fmt not found'
t = t.replace(old, new, 1)
open(p, 'wb').write(t.encode(enc))
print('fmt fixed, enc=', enc)
