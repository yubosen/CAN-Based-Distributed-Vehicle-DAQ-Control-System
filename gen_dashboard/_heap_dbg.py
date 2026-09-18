# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

# main.c（GBK）：osKernelStart 前打印空闲堆
p = root + r'\Core\Src\main.c'
t = io.open(p, encoding='gbk').read()
old = '  MX_FREERTOS_Init();\n  debug_printf("[DBG] freertos init done");'
new = '  MX_FREERTOS_Init();\n  debug_printf("[DBG] freertos init done");\n  debug_printf("[DBG] free heap=%d", (int)xPortGetFreeHeapSize());'
if 'free heap' not in t:
    assert old in t, 'anchor not found'
    t = t.replace(old, new, 1)
    open(p, 'wb').write(t.encode('gbk'))
    print('main.c: free heap log added')
else:
    print('main.c: already present')

# main.c 需要 FreeRTOS.h（xPortGetFreeHeapSize）
if '#include "FreeRTOS.h"' not in t:
    # 在 #include "main.h" 后加
    t2 = io.open(p, encoding='gbk').read()
    old2 = '#include "main.h"'
    new2 = '#include "main.h"\n#include "FreeRTOS.h"'
    if old2 in t2:
        t2 = t2.replace(old2, new2, 1)
        open(p, 'wb').write(t2.encode('gbk'))
        print('main.c: FreeRTOS.h include added')
