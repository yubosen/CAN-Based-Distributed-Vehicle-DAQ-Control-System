# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\main.c'
raw = open(p, 'rb').read()
t = raw.decode('gbk', errors='replace')
lines = t.splitlines()

# 1. 删除 obd_pid_list 定义（static const uint8_t obd_pid_list[] ... 到 };）
out = []
skip = False
for l in lines:
    if 'static const uint8_t obd_pid_list' in l:
        skip = True
        continue
    if skip:
        if l.strip() == '};':
            skip = False
        continue
    out.append(l)
lines = out

# 2. 删除 can_timer_cb 前向声明
out = []
for l in lines:
    if 'static void can_timer_cb(lv_timer_t * t);' in l:
        continue
    out.append(l)
lines = out

# 3. 删除 lv_timer_create(can_timer_cb, ...) 行
out = []
for l in lines:
    if 'lv_timer_create(can_timer_cb' in l:
        continue
    out.append(l)
lines = out

# 4. 删除 can_timer_cb 函数定义（static void can_timer_cb(lv_timer_t * t) 到其结束 }）
out = []
i = 0
while i < len(lines):
    l = lines[i]
    if 'static void can_timer_cb(lv_timer_t * t)' in l:
        # 跳过函数体直到闭合 }（深度匹配）
        depth = 0
        while i < len(lines):
            s = lines[i]
            depth += s.count('{') - s.count('}')
            i += 1
            if depth == 0:
                break
        continue
    out.append(l)
    i += 1
lines = out

# 写回 GBK
open(p, 'wb').write('\n'.join(lines).encode('gbk'))
print('main.c updated')

# 验证：确认无 can_timer_cb / obd_pid_list 残留
t2 = io.open(p, encoding='gbk', errors='replace').read()
for i, l in enumerate(t2.splitlines(), start=1):
    if 'can_timer_cb' in l or 'obd_pid_list' in l:
        print(f'残留 {i}: {l.strip()[:100]}')
print('--- 定时器创建区 ---')
for i, l in enumerate(t2.splitlines(), start=1):
    if 125 <= i <= 140:
        print(f'{i}: {l}')
