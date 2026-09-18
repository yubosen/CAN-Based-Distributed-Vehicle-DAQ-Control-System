# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Middlewares\Third_Party\FreeRTOS\Source\portable\RVDS\ARM_CM4F\port.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.splitlines()

# 确认当前没有 ulDbgTickCnt（避免重复插入）
has_dbg = any('ulDbgTickCnt' in l for l in lines)
if not has_dbg:
    new_lines = []
    for i, l in enumerate(lines):
        new_lines.append(l)
        if l.strip() == 'void xPortSysTickHandler( void )':
            j = i + 1
            while j < len(lines) and lines[j].strip() == '':
                j += 1
            if j < len(lines) and lines[j].strip() == '{':
                new_lines.append('\tstatic uint32_t ulDbgTickCnt = 0;')
                new_lines.append('\tif( ( ulDbgTickCnt++ % 1000 ) == 0 )')
                new_lines.append('\t\tdebug_printf("[DBG] tick %u", ( unsigned ) ( ulDbgTickCnt / 1000 ) );')
                new_lines.append('')
    open(p, 'wb').write('\n'.join(new_lines).encode('utf-8'))
    print('tick heartbeat inserted')
else:
    print('already present')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode('utf-8', errors='replace')
lines2 = t2.splitlines()
for i, l in enumerate(lines2, start=1):
    if 'ulDbgTickCnt' in l or 'xPortSysTickHandler' in l or 'DBG' in l:
        print(f'{i}: {l}')
