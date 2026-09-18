# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

def load(p):
    raw = open(p, 'rb').read()
    for enc in ('gbk', 'utf-8'):
        try:
            return raw.decode(enc), enc
        except:
            continue
    return raw.decode('gbk', errors='replace'), 'gbk'

# 1. dashboard_driving.c：加速度直接取每秒速度变化（该函数固定 1s 调用一次）
p1 = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_driving.c'
t, enc1 = load(p1)
print('dashboard_driving.c enc:', enc1)

old = '''    float dt = (g_car.driving_time > last_time) ?
        (float)(g_car.driving_time - last_time) : 1.0f;
    float accel = (g_car.speed - last_speed) / dt;'''
new = '''    /* \u6bcf 1 \u79d2\u7531\u5b9a\u65f6\u5668\u8c03\u7528\u4e00\u6b21\uff0c\u52a0\u901f\u5ea6\u76f4\u63a5\u53d6\u6bcf\u79d2\u901f\u5ea6\u53d8\u5316 (km/h/s) */
    float accel = g_car.speed - last_speed;'''
assert old in t, 'driving anchor not found'
t = t.replace(old, new, 1)
open(p1, 'wb').write(t.encode(enc1))
print('dashboard_driving.c fixed')

# 2. car_sim.c：driving_time 按秒递增（car_simulate 每 20ms 调一次）
p2 = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\car_sim.c'
t, enc2 = load(p2)
print('car_sim.c enc:', enc2)

old = '''    /* \u9a7e\u9a76\u65f6\u957f\u9012\u589e */
    g_car.driving_time++;'''
new = '''    /* \u9a7e\u9a76\u65f6\u957f\u6309\u79d2\u9012\u589e\uff08\u6b64\u51fd\u6570\u6bcf 20ms \u8c03\u7528\u4e00\u6b21\uff09 */
    {
        static float sim_dt_acc = 0;
        sim_dt_acc += 0.02f;
        if (sim_dt_acc >= 1.0f)
        {
            sim_dt_acc -= 1.0f;
            g_car.driving_time++;
        }
    }'''
assert old in t, 'car_sim anchor not found'
t = t.replace(old, new, 1)
open(p2, 'wb').write(t.encode(enc2))
print('car_sim.c fixed')
