# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\freertos.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')

# 在 task_can 函数体前补回函数签名 + {
old = '''/* USER CODE END Header_task_can */
  /* USER CODE BEGIN task_can */'''
new = '''/* USER CODE END Header_task_can */
__weak void task_can(void *argument)
{
  /* USER CODE BEGIN task_can */'''
assert old in t, 'anchor not found'
t = t.replace(old, new, 1)
open(p, 'wb').write(t.encode('utf-8'))
print('task_can signature restored')

# 验证
t2 = io.open(p, encoding='utf-8', errors='replace').read()
for i, l in enumerate(t2.splitlines(), start=1):
    if 126 <= i <= 135:
        print(f'{i}: {l}')
