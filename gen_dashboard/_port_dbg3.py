# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Middlewares\Third_Party\FreeRTOS\Source\portable\RVDS\ARM_CM4F\port.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.splitlines()

# 1. 删除 vPortSVCHandler 里的 bl
out = []
for l in lines:
    if l.strip() == 'bl vPortSVCHandler_DBG':
        continue
    out.append(l)
lines = out

# 2. 删除 vPortSVCHandler_DBG 实现和声明
out = []
skip = False
for l in lines:
    if l.strip() == 'void vPortSVCHandler_DBG(void);':
        skip = True
        continue
    if l.strip() == 'void vPortSVCHandler_DBG(void)':
        skip = True
        continue
    if skip:
        # 跳过直到函数结束（遇到下一个 '}' 后空行/分隔线）
        if l.strip() == '}':
            skip = False
            continue
        if l.strip() == '/*-----------------------------------------------------------*/':
            continue
        continue
    out.append(l)
lines = out

# 3. vPortSysTickHandler 加 tick 心跳（每秒一次）
new_lines = []
for i, l in enumerate(lines):
    new_lines.append(l)
    if l.strip() == 'void vPortSysTickHandler( void )':
        # 找下一个 { 后插入
        j = i + 1
        while j < len(lines) and lines[j].strip() == '':
            j += 1
        if j < len(lines) and lines[j].strip() == '{':
            # 在 { 后插入心跳（用 i 位置对应 new_lines 的长度计算）
            new_lines.append('\tstatic uint32_t ulDbgTickCnt = 0;')
            new_lines.append('\tif( ( ulDbgTickCnt++ % 1000 ) == 0 )')
            new_lines.append('\t\tdebug_printf("[DBG] tick %u", ( unsigned ) ( ulDbgTickCnt / 1000 ) );')
            new_lines.append('')

open(p, 'wb').write('\n'.join(new_lines).encode('utf-8'))
print('done')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode('utf-8', errors='replace')
lines2 = t2.splitlines()
for i, l in enumerate(lines2, start=1):
    if 'vPortSVCHandler_DBG' in l or 'bl vPortSVC' in l:
        print(f'残留 {i}: {l}')
    if 'vPortSysTickHandler' in l or 'ulDbgTickCnt' in l:
        print(f'{i}: {l}')
