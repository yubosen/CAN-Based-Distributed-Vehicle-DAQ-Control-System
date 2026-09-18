# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\_dis.txt'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.split('\r\n')

print('=== 反汇编中 BKPT 指令 ===')
cnt = 0
for i, l in enumerate(lines):
    if 'bkpt' in l.lower():
        print('L%d: %s' % (i+1, l[:160]))
        cnt += 1
        if cnt > 20:
            break
if cnt == 0:
    print('（无反汇编 BKPT）')

print()
print('=== get_angle 的调用者（BL get_angle）===')
for i, l in enumerate(lines):
    if 'bl get_angle' in l.lower() or 'BL get_angle' in l:
        lo = max(0, i-6)
        hi = min(len(lines), i+2)
        for j in range(lo, hi):
            print('L%d: %s' % (j+1, lines[j][:170]))
        print('  ---')
