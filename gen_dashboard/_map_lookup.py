# -*- coding: utf-8 -*-
import sys, io, re
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
m = root + r'\MDK-ARM\gen_dashboard\gen_dashboard.map'
t = io.open(m, encoding='utf-8', errors='replace').read()
lines = t.splitlines()

targets = [0x080143FE, 0x08007072, 0x08007073]
funcs = []
for l in lines:
    mm = re.match(r'\s*(0x\w+)\s+(\w+)\s+(\S+)', l)
    if mm:
        try:
            addr = int(mm.group(1), 16)
        except:
            continue
        if 0x08000000 <= addr <= 0x08050000:
            funcs.append((addr, mm.group(2), mm.group(3)))
funcs.sort()

for tgt in targets:
    best = None
    for addr, name, typ in funcs:
        if addr <= tgt:
            best = (addr, name)
        else:
            break
    if best:
        off = tgt - best[0]
        print('target 0x%08X: %s @ 0x%08X +0x%X' % (tgt, best[1], best[0], off))
    else:
        print('target 0x%08X: not found' % tgt)

print()
print('=== 0x08014200-0x08014500 区域符号 ===')
for addr, name, typ in funcs:
    if 0x08014200 <= addr <= 0x08014500:
        print('  %08X %-30s %s' % (addr, name, typ))

print()
print('=== 0x08006E00-0x08007200 区域符号 ===')
for addr, name, typ in funcs:
    if 0x08006E00 <= addr <= 0x08007200:
        print('  %08X %-30s %s' % (addr, name, typ))
