# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
raw = open(r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\_dis2.txt', 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.split('\r\n')

idx = None
for i, l in enumerate(lines):
    if '0x080390d4' in l.lower() or '080390d4' in l.lower():
        idx = i
        break
print('idx:', idx)
if idx is not None:
    lo = max(0, idx-15)
    hi = min(len(lines), idx+8)
    for j in range(lo, hi):
        print('L%d: %s' % (j+1, lines[j][:170]))

# 找最近的函数名（向上）
print()
print('=== 向上找函数名 ===')
for j in range(idx, max(0, idx-200), -1):
    l = lines[j]
    if '    i.' in l or (l.strip() and not l.strip().startswith('0x') and ':' not in l and '(' not in l and not l.strip().startswith('*')):
        print('L%d: %s' % (j+1, l[:150]))
        break
