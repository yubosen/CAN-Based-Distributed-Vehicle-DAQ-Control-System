# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\_dis.txt'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.split('\r\n')

# 找 0x080143ee 附近反汇编 + 函数名（向上找最近的函数标签）
idx = None
for i, l in enumerate(lines):
    if '0x080143ee' in l.lower() or '080143ee' in l.lower():
        idx = i
        break
print('idx:', idx)
if idx is not None:
    lo = max(0, idx-40)
    hi = min(len(lines), idx+10)
    for j in range(lo, hi):
        print('L%d: %s' % (j+1, lines[j][:175]))
