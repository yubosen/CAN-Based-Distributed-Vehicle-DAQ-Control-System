# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\main.c'
raw = open(p, 'rb').read()
t = raw.decode('gbk', errors='replace')
lines = t.splitlines()

# 删除 can_timer_cb 残留块：从 "/* ---- 车机仪表定时器回调 ---- */" 到其后的完整闭合 }
out = []
i = 0
removed = 0
while i < len(lines):
    l = lines[i]
    if '车机仪表定时器回调' in l or ('CAN 数据定时器' in l and i+1 < len(lines) and '{' in lines[i+2]):
        # 找到这块的起始（注释块），然后找函数体 { 到 }
        j = i
        depth = 0
        body_started = False
        while j < len(lines):
            s = lines[j]
            # 从含 { 的行开始计数
            if '{' in s:
                body_started = True
            if body_started:
                depth += s.count('{') - s.count('}')
                if depth == 0 and body_started:
                    break
            j += 1
        i = j + 1
        removed += 1
        continue
    out.append(l)
    i += 1

open(p, 'wb').write('\n'.join(out).encode('gbk'))
print('removed blocks:', removed)

# 验证
t2 = io.open(p, encoding='gbk', errors='replace').read()
lines2 = t2.splitlines()
for i, l in enumerate(lines2, start=1):
    if 'can_timer_cb' in l or 'obd_pid_list' in l or '车机仪表' in l or 'CAN 数据定时器' in l:
        print(f'残留 {i}: {l.strip()[:100]}')
print('--- 定时器回调区 ---')
for i, l in enumerate(lines2, start=1):
    if 200 <= i <= 235:
        print(f'{i}: {l}')
