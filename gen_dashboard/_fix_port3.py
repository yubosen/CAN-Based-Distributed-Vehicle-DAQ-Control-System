# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Middlewares\Third_Party\FreeRTOS\Source\portable\RVDS\ARM_CM4F\port.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.splitlines()

# 1. 删除函数内的 extern 声明（两处）
out = []
removed = 0
for l in lines:
    if l.strip().startswith('extern void debug_printf') and removed < 2:
        removed += 1
        continue
    out.append(l)
lines = out

# 2. 顶部加文件级 extern（在 #include 之后第一个空行处插入）
top_idx = None
for i, l in enumerate(lines):
    if l.startswith('#include'):
        top_idx = i
if top_idx is not None:
    # 在 include 块后（找最后一个 #include 后的空行）
    ins_at = top_idx
    for j in range(top_idx, min(top_idx+15, len(lines))):
        if lines[j].strip() == '':
            ins_at = j
            break
    lines.insert(ins_at+1, 'extern void debug_printf(const char *fmt, ...);')
    lines.insert(ins_at+2, '')

open(p, 'wb').write('\n'.join(lines).encode('utf-8'))
print('done, removed extern:', removed)

# 验证顶部
raw2 = open(p, 'rb').read()
t2 = raw2.decode('utf-8', errors='replace')
lines2 = t2.splitlines()
for i, l in enumerate(lines2, start=1):
    if 'debug_printf' in l:
        print(f'{i}: {l}')
