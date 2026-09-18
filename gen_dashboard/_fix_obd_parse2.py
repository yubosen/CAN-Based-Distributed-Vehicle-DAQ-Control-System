# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\can_obd.c'
raw = open(p, 'rb').read()
t = raw.decode('gbk', errors='replace')

repl = [
    ('if (dlc < 3) return;', 'if (dlc < 4) return;'),                       # 需要 4 字节: 字节数+41+PID+数据
    ('pid = d[1];   /* \u6570\u636e\u7b2c 2 \u5b57\u8282\u4e3a PID */', 'pid = d[2];   /* \u6807\u51c6\u683c\u5f0f: d[0]=\u5b57\u8282\u6570 d[1]=41 d[2]=PID */'),
    ('g_car.rpm = (float)(((uint16_t)d[2] << 8) | d[3]) / 4.0f;', 'g_car.rpm = (float)(((uint16_t)d[3] << 8) | d[4]) / 4.0f;'),
    ('g_car.speed = (float)d[2];', 'g_car.speed = (float)d[3];'),
    ('g_car.temp = (float)d[2] - 40.0f;', 'g_car.temp = (float)d[3] - 40.0f;'),
    ('g_car.voltage = (float)d[2] / 4.0f;', 'g_car.voltage = (float)d[3] / 4.0f;'),
    ('g_car.throttle = (float)d[2] * 100.0f / 255.0f;', 'g_car.throttle = (float)d[3] * 100.0f / 255.0f;'),
    ('g_car.engine_load = (float)d[2] * 100.0f / 255.0f;', 'g_car.engine_load = (float)d[3] * 100.0f / 255.0f;'),
    ('g_car.oil_temp = (float)d[2] - 40.0f;', 'g_car.oil_temp = (float)d[3] - 40.0f;'),
]
for old, new in repl:
    if old in t:
        t = t.replace(old, new, 1)
        print('OK :', old[:60])
    else:
        print('MISS:', old[:60])

open(p, 'wb').write(t.encode('gbk'))
print('--- done ---')
