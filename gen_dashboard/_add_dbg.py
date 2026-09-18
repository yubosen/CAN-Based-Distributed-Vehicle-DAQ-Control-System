# -*- coding: utf-8 -*-
import sys, io, re
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

# 1. main.c 加启动日志（GBK）
p = root + r'\Core\Src\main.c'
t = io.open(p, encoding='gbk').read()
pairs = [
    ('  dashboard_init();                /* 仪表盘 UI 构建 */',
     '  dashboard_init();                /* 仪表盘 UI 构建 */\n  debug_printf("[DBG] dashboard init done");'),
    ('  MX_FREERTOS_Init();',
     '  MX_FREERTOS_Init();\n  debug_printf("[DBG] freertos init done");'),
    ('  osKernelStart();',
     '  osKernelStart();\n  debug_printf("[DBG] kernel start");'),
]
for old, new in pairs:
    if old in t and '[DBG]' + old[old.find('['):] not in t:
        t = t.replace(old, new, 1)
        print('main.c: added', new.split(';')[1].strip()[:40])
open(p, 'wb').write(t.encode('gbk'))

# 2. freertos.c 加 task_lvgl 心跳日志（UTF-8）
p = root + r'\Core\Src\freertos.c'
raw = open(p, 'rb').read()
try: t = raw.decode('utf-8')
except: t = raw.decode('gbk', errors='replace')
old = '    lv_timer_handler();         /* LVGL 任务处理：刷新屏幕 + 运行 LVGL 定时器 */\n    osDelay(20);'
if old in t and 'lvgl running' not in t:
    new = old + '''
    {
        static uint16_t cnt = 0;
        if (++cnt >= 50) { cnt = 0; printf("[DBG] lvgl running"); }
    }'''
    t = t.replace(old, new, 1)
    # printf 需要 stdio
    if '#include "stdio.h"' not in t:
        t = t.replace('#include "cmsis_os.h"', '#include "cmsis_os.h"\n#include "stdio.h"', 1)
    print('freertos.c: added lvgl heartbeat')
open(p, 'wb').write(t.encode('utf-8'))

print('done')
