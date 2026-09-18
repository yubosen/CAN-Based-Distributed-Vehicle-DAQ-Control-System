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

# 删除 HardFault_Handler 函数后的残留（直到下一个函数签名）
start = None
for i, l in enumerate(lines):
    if l.strip() == 'void HardFault_Handler(void)':
        start = i
        break
# 找函数正确结束：HardFault 的闭合 } = 匹配 ( { = 1 ) 的 }，或找下一个 void xxx_Handler
end = None
depth = 0
for i in range(start, len(lines)):
    s = lines[i].strip()
    if s == 'void HardFault_Handler(void)':
        depth = 1
        continue
    if depth >= 1:
        depth += s.count('{') - s.count('}')
        if depth == 0:
            end = i
            break
print('start:', start, 'end:', end)

# 删除 end+1 到下一个函数前的残留（while 1 块等）
next_fn = None
for i in range(end+1, len(lines)):
    if 'void ' in lines[i] and '(' in lines[i] and ')' in lines[i] and '{' not in lines[i] and ';' not in lines[i]:
        if 'USER CODE' not in lines[i]:
            next_fn = i
            break
print('next_fn:', next_fn)

if next_fn is not None:
    out = lines[:end+1] + [''] + lines[next_fn:]
else:
    out = lines[:end+1] + [''] + lines[end+1:]
open(p, 'wb').write('\n'.join(out).encode(enc))
print('cleaned')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode(enc, errors='replace')
for i, l in enumerate(t2.splitlines(), start=1):
    if 85 <= i <= 125:
        print(f'{i}: {l}')
