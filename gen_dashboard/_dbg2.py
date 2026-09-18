# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

# 1. freertos.c：task_can 加心跳（UTF-8）
p = root + r'\Core\Src\freertos.c'
raw = open(p, 'rb').read()
try: t = raw.decode('utf-8')
except: t = raw.decode('gbk', errors='replace')
old = '''  for(;;)
  {
    osDelay(20);
  }
  /* USER CODE END task_can */'''
new = '''  for(;;)
  {
    osDelay(20);
    {
        static uint16_t cnt = 0;
        if (++cnt >= 50) { cnt = 0; printf("[DBG] can running"); }
    }
  }
  /* USER CODE END task_can */'''
if 'can running' not in t:
    assert old in t, 'task_can loop not found'
    t = t.replace(old, new, 1)
    io.open(p, 'w', encoding='utf-8', newline='\n').write(t)
    print('freertos.c: task_can heartbeat added')
else:
    print('already present')

# 2. car_dashboard.c：dashboard_update / dashboard_is_ready / g_cur_page 初始化
import glob, re
for f in glob.glob(root + r'\**\car_dashboard.c', recursive=True):
    raw = open(f, 'rb').read()
    try: tt = raw.decode('gbk')
    except: tt = raw.decode('utf-8', errors='replace')
    lines = tt.splitlines()
    print('====', f.split('\\')[-1], '====')
    for i, l in enumerate(lines, start=1):
        if re.search(r'void dashboard_update|dashboard_is_ready|g_cur_page\s*=|dashboard_is_ready\(\)', l):
            print(f'{i}: {l.strip()[:100]}')
    # 打印 dashboard_update 函数体（找函数定义位置）
    for i, l in enumerate(lines, start=1):
        if 'void dashboard_update' in l:
            print(f'--- dashboard_update at L{i}, body ---')
            for j in range(i, min(i+40, len(lines)+1)):
                print(f'{j}: {lines[j-1]}')
            break
