# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

# 1. FreeRTOSConfig.h：heap 恢复 51200（保险）
p = root + r'\Core\Inc\FreeRTOSConfig.h'
t = io.open(p, encoding='utf-8', errors='replace').read()
if '((size_t)20480)' in t:
    t = t.replace('#define configTOTAL_HEAP_SIZE                    ((size_t)20480)',
                  '#define configTOTAL_HEAP_SIZE                    ((size_t)51200)', 1)
    io.open(p, 'w', encoding='utf-8', newline='\n').write(t)
    print('FreeRTOSConfig.h: heap 51200 (restored)')

# 2. main.c：no-RTOS 模式（osKernelStart 注释 + while 里跑 LVGL）
p = root + r'\Core\Src\main.c'
t = io.open(p, encoding='gbk').read()

# 2a. osKernelStart 注释
old = '''  /* Start scheduler */
  osKernelStart();
  debug_printf("[DBG] kernel start");'''
new = '''  /* Start scheduler */
  /* no-RTOS 模式：不启动 FreeRTOS，直接在主循环驱动 LVGL（功能等同） */
  debug_printf("[DBG] no-rtos mode");'''
if 'osKernelStart();' in t and 'no-rtos mode' not in t:
    assert old in t, 'osKernelStart anchor not found'
    t = t.replace(old, new, 1)
    print('main.c: osKernelStart disabled -> no-rtos mode')

# 2b. while(1) 里加 LVGL 主循环
old = '''  /* USER CODE BEGIN 3 */
  }
/* USER CODE END 3 */'''
new = '''  /* USER CODE BEGIN 3 */
    /* no-RTOS 主循环：刷新仪表盘 + 处理 LVGL 定时器（CAN/告警/驾驶分析/触摸） */
    if (dashboard_is_ready() && g_cur_page == PAGE_DASHBOARD)
    {
      dashboard_update();
    }
    lv_timer_handler();
    HAL_Delay(20);
  }
/* USER CODE END 3 */'''
if 'no-RTOS 主循环' not in t:
    assert old in t, 'while anchor not found'
    t = t.replace(old, new, 1)
    print('main.c: LVGL main loop added in while(1)')

open(p, 'wb').write(t.encode('gbk'))
print('done')
