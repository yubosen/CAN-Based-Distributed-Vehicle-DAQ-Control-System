# -*- coding: utf-8 -*-
import sys, io, glob
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

print('==== 搜索 vApplicationGet*Memory 定义 ====')
for f in glob.glob(root + r'\**\*.c', recursive=True):
    try:
        raw = open(f, 'rb').read()
        try: t = raw.decode('gbk')
        except: t = raw.decode('utf-8', errors='replace')
    except:
        continue
    for i, l in enumerate(t.splitlines(), start=1):
        if ('vApplicationGetIdleTaskMemory' in l or 'vApplicationGetTimerTaskMemory' in l) and 'extern' not in l and 'refers' not in l:
            print(f'{f.split(chr(92))[-1]} L{i}: {l.strip()[:120]}')

print()
print('==== cmsis_os2.c vApplicationGet* 上下文 ====')
f = root + r'\Middlewares\Third_Party\FreeRTOS\Source\CMSIS_RTOS_V2\cmsis_os2.c'
raw = open(f, 'rb').read()
try: t = raw.decode('utf-8')
except: t = raw.decode('gbk', errors='replace')
lines = t.splitlines()
for i in range(2455, 2485):
    if i <= len(lines):
        print(f'{i}: {lines[i-1]}')
