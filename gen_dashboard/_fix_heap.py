# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

# 1. FreeRTOSConfig.h：heap 20480 -> 51200
p = root + r'\Core\Inc\FreeRTOSConfig.h'
t = io.open(p, encoding='utf-8', errors='replace').read()
old = '#define configTOTAL_HEAP_SIZE                    ((size_t)20480)'
new = '#define configTOTAL_HEAP_SIZE                    ((size_t)51200)'
assert old in t, 'heap line not found'
t = t.replace(old, new, 1)
io.open(p, 'w', encoding='utf-8', newline='\n').write(t)
print('FreeRTOSConfig.h heap: 20480 -> 51200')

# 2. freertos.c：MX_FREERTOS_Init 后打印任务 handle
p = root + r'\Core\Src\freertos.c'
raw = open(p, 'rb').read()
try: t = raw.decode('utf-8')
except: t = raw.decode('gbk', errors='replace')
old = '  /* USER CODE BEGIN RTOS_THREADS */'
new = '  debug_printf("[DBG] task can=0x%X lvgl=0x%X", (unsigned int)Task_canHandle, (unsigned int)Task_lvglHandle);\n\n  /* USER CODE BEGIN RTOS_THREADS */'
if 'task can=' not in t:
    assert old in t, 'threads anchor not found'
    t = t.replace(old, new, 1)
    io.open(p, 'w', encoding='utf-8', newline='\n').write(t)
    print('freertos.c: task handle log added')
else:
    print('freertos.c: log already present')
