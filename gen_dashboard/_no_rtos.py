# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Core\Src\main.c'
t = io.open(p, encoding='gbk').read()

# 1. osKernelStart 注释掉，标记 no-rtos 模式
old = '''  /* Start scheduler */
  osKernelStart();
  debug_printf("[DBG] kernel start");'''
new = '''  /* Start scheduler */
  // osKernelStart();   // 【临时诊断】绕过 FreeRTOS，直接跑 LVGL
  debug_printf("[DBG] no-rtos mode");'''
if 'no-rtos mode' not in t:
    assert old in t, 'osKernelStart anchor not found'
    t = t.replace(old, new, 1)
    print('main.c: osKernelStart disabled')

# 2. while(1) 里加 LVGL 主循环
old = '''  /* USER CODE END WHILE */

  /* USER CODE BEGIN 3 */
  }
/* USER CODE END 4 */'''
new = '''  /* USER CODE END WHILE */

  /* USER CODE BEGIN 3 */
    /* 【临时诊断】直接跑 LVGL 主循环（不经过 FreeRTOS） */
    if (dashboard_is_ready() && g_cur_page == PAGE_DASHBOARD)
    {
      dashboard_update();
    }
    lv_timer_handler();
    HAL_Delay(20);
  }
/* USER CODE END 4 */'''
if 'no-rtos' not in t or 'lv_timer_handler();' not in t.split('USER CODE BEGIN 3')[1][:500]:
    pass
if '临时诊断' not in t:
    assert old in t, 'while loop anchor not found'
    t = t.replace(old, new, 1)
    print('main.c: LVGL main loop added in while(1)')

open(p, 'wb').write(t.encode('gbk'))
print('done')
