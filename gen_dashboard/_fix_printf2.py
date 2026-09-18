# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\freertos.c'
raw = open(p, 'rb').read()
try:
    t = raw.decode('utf-8')
    enc = 'utf-8'
except:
    t = raw.decode('gbk', errors='replace')
    enc = 'gbk'
print('enc:', enc)

# 1. include：加 debug_uart.h
if '#include "debug_uart.h"' not in t:
    # 在 stdio.h 后加
    if '#include "stdio.h"' in t:
        t = t.replace('#include "stdio.h"', '#include "stdio.h"\n#include "debug_uart.h"', 1)
    else:
        t = t.replace('#include "FreeRTOS.h"', '#include "FreeRTOS.h"\n#include "debug_uart.h"', 1)
    print('debug_uart.h added')

# 2. printf → debug_printf
cnt = t.count('printf(')
t = t.replace('printf(', 'debug_printf(')
print('replaced printf occurrences:', cnt)

open(p, 'wb').write(t.encode(enc))
print('done')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode(enc, errors='replace')
for i, l in enumerate(t2.splitlines(), start=1):
    if 'debug_printf' in l or 'stdio' in l or 'debug_uart' in l:
        print(f'{i}: {l.strip()[:120]}')
