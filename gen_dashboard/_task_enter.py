# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

# 1. FreeRTOSConfig.h：configASSERT 改为空（排除断言死循环）
p = root + r'\Core\Inc\FreeRTOSConfig.h'
t = io.open(p, encoding='utf-8', errors='replace').read()
old = '#define configASSERT( x ) if ((x) == 0) {taskDISABLE_INTERRUPTS(); for( ;; );}'
new = '#define configASSERT( x ) ((void)0)'
if old in t:
    t = t.replace(old, new, 1)
    io.open(p, 'w', encoding='utf-8', newline='\n').write(t)
    print('FreeRTOSConfig.h: configASSERT disabled')
else:
    print('configASSERT already handled?', 'configASSERT' in t)

# 2. freertos.c：task_can / task_lvgl 函数体第一行加日志
p = root + r'\Core\Src\freertos.c'
raw = open(p, 'rb').read()
try: t = raw.decode('utf-8')
except: t = raw.decode('gbk', errors='replace')

old_can = '  /* USER CODE BEGIN task_can */'
new_can = '  /* USER CODE BEGIN task_can */\n  printf("[DBG] can task enter");'
if 'can task enter' not in t:
    assert old_can in t
    t = t.replace(old_can, new_can, 1)
    print('freertos.c: can task enter added')

old_lvgl = '  /* USER CODE BEGIN task_lvgl */'
new_lvgl = '  /* USER CODE BEGIN task_lvgl */\n  printf("[DBG] lvgl task enter");'
if 'lvgl task enter' not in t:
    assert old_lvgl in t
    t = t.replace(old_lvgl, new_lvgl, 1)
    print('freertos.c: lvgl task enter added')

io.open(p, 'w', encoding='utf-8', newline='\n').write(t)
