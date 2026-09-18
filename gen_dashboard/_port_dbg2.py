# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Middlewares\Third_Party\FreeRTOS\Source\portable\RVDS\ARM_CM4F\port.c'
raw = open(p, 'rb').read()
try: t = raw.decode('utf-8')
except: t = raw.decode('gbk', errors='replace')
lines = t.splitlines()

changed = []

# 1. xPortStartScheduler 开头（L300-301 之间）加打印
for i, l in enumerate(lines):
    if l.strip() == 'BaseType_t xPortStartScheduler( void )':
        lines.insert(i+1, '\textern void debug_printf(const char *fmt, ...);')
        lines.insert(i+2, '\tdebug_printf("[DBG] XPS enter");')
        changed.append('XPS enter @ L' + str(i+1))
        break

# 2. prvStartFirstTask(); 调用前加打印（L396）
for i, l in enumerate(lines):
    if l.strip() == 'prvStartFirstTask();':
        lines.insert(i, '\tdebug_printf("[DBG] start first task");')
        changed.append('start first task @ L' + str(i+1))
        break

# 3. vPortSVCHandler 汇编入口加 bl
for i, l in enumerate(lines):
    if l.strip() == '__asm void vPortSVCHandler( void )':
        # 找到函数体（下一行 { 之后）
        j = i + 2
        while j < len(lines) and lines[j].strip() == '':
            j += 1
        if j < len(lines) and lines[j].strip() == 'PRESERVE8':
            lines.insert(j+1, '\tbl vPortSVCHandler_DBG')
            changed.append('SVC bl @ L' + str(j+2))
        break

# 4. vPortSVCHandler_DBG 实现 + 声明（插在 vPortSVCHandler 函数定义前）
dbg_impl = [
    'void vPortSVCHandler_DBG(void);',
    '',
    'void vPortSVCHandler_DBG(void)',
    '{',
    '\textern void debug_printf(const char *fmt, ...);',
    '\tdebug_printf("[DBG] SVC reached");',
    '}',
    '/*-----------------------------------------------------------*/',
    '',
]
for i, l in enumerate(lines):
    if l.strip() == '__asm void vPortSVCHandler( void )':
        for k, ins in enumerate(dbg_impl):
            lines.insert(i+k, ins)
        changed.append('DBG impl @ L' + str(i+1))
        break

open(p, 'wb').write('\n'.join(lines).encode('utf-8'))
print('修改完成:', changed)
