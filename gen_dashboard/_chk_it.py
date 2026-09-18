# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\stm32f4xx_it.c'
raw = open(p, 'rb').read()
try:
    t = raw.decode('utf-8')
    enc = 'utf-8'
except:
    t = raw.decode('gbk', errors='replace')
    enc = 'gbk'

lines = t.splitlines()

# 定位 HardFault_Handler 区域
start = None
for i, l in enumerate(lines):
    if l.strip() == 'void HardFault_Handler(void)':
        start = i
        break

# 找到函数结束的 while(1) 块
end = None
for i in range(start, len(lines)):
    if lines[i].strip() == 'while (1)':
        end = i
        break

print('start:', start, 'end:', end)
# 打印当前区域
for i in range(start, min(end+6, len(lines))):
    print(f'{i+1}: {lines[i]}')
