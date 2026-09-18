# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\_dis.txt'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.split('\r\n')
print('lines:', len(lines))

targets = ['143fe', '143fc', '143f8', '143f4', '07072', '07070', '0706e', '0706c']
for tgt in targets:
    hits = [i for i, l in enumerate(lines) if tgt in l.lower()]
    print(tgt, 'hits:', len(hits))
    for i in hits[:3]:
        lo = max(0, i-2)
        hi = min(len(lines), i+3)
        for j in range(lo, hi):
            print('  L%d: %s' % (j+1, lines[j][:170]))
        print('  ---')
