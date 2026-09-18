# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Middlewares\Third_Party\FreeRTOS\Source\portable\RVDS\ARM_CM4F\port.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.splitlines()

# 移除错误的插入（签名后 static 等 4 行）
out = []
for l in lines:
    if l.strip() == 'static uint32_t ulDbgTickCnt = 0;':
        continue
    if l.strip() == 'if( ( ulDbgTickCnt++ % 1000 ) == 0 )':
        continue
    if l.strip().startswith('debug_printf("[DBG] tick'):
        continue
    out.append(l)
lines = out

# 正确插入：找到签名行，再找其后的 { 行，在 { 行后插入
new_lines = []
i = 0
while i < len(lines):
    l = lines[i]
    new_lines.append(l)
    if l.strip() == 'void xPortSysTickHandler( void )':
        # 向后找 { （跳过空行）
        j = i + 1
        while j < len(lines) and lines[j].strip() == '':
            j += 1
        if j < len(lines) and lines[j].strip() == '{':
            # 把 { 加入后插入心跳
            new_lines.append(lines[j])
            new_lines.append('\tstatic uint32_t ulDbgTickCnt = 0;')
            new_lines.append('\tif( ( ulDbgTickCnt++ % 1000 ) == 0 )')
            new_lines.append('\t\tdebug_printf("[DBG] tick %u", ( unsigned ) ( ulDbgTickCnt / 1000 ) );')
            new_lines.append('')
            i = j + 1
            continue
    i += 1

open(p, 'wb').write('\n'.join(new_lines).encode('utf-8'))
print('fixed')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode('utf-8', errors='replace')
lines2 = t2.splitlines()
for i, l in enumerate(lines2, start=1):
    if 500 <= i <= 520:
        print(f'{i}: {l}')
