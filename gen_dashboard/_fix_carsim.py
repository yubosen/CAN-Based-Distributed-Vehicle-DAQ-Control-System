# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\car_sim.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')

# 纯代码锚点：g_car.driving_time++ 在文件末尾唯一
old = '    g_car.driving_time++;'
assert old in t, 'anchor not found'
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
t = t.replace(old, new, 1)
open(p, 'wb').write(t.encode('utf-8'))
print('car_sim.c fixed')

# 验证
t2 = io.open(p, encoding='utf-8', errors='replace').read()
for i, l in enumerate(t2.splitlines(), start=1):
    if i >= 156:
        print(f'{i}: {l}')
