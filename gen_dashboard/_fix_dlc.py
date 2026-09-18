# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\freertos.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')

old = '      obd_parse_frame(rx_id, rx_data, &rx_dlc);'
new = '      obd_parse_frame(rx_id, rx_data, rx_dlc);'
assert old in t, 'anchor not found'
t = t.replace(old, new, 1)
open(p, 'wb').write(t.encode('utf-8'))
print('fixed')
