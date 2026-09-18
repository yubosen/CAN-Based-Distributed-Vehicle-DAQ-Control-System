# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Core\Src\main.c'
t = io.open(p, encoding='gbk').read()

old = '''    /* USER CODE BEGIN 3 */
  }
/* USER CODE END 4 */'''
new = '''    /* USER CODE BEGIN 3 */
    /* 【临时诊断】直接跑 LVGL 主循环（绕过 FreeRTOS） */
    if (dashboard_is_ready() && g_cur_page == PAGE_DASHBOARD)
    {
      dashboard_update();
    }
    lv_timer_handler();
    HAL_Delay(20);
  }
/* USER CODE END 4 */'''
assert old in t, 'anchor not found'
assert 'lv_timer_handler();' not in t.split('USER CODE BEGIN 3')[1][:300], 'already added'
t = t.replace(old, new, 1)
open(p, 'wb').write(t.encode('gbk'))
print('main.c: LVGL main loop added in while(1)')
