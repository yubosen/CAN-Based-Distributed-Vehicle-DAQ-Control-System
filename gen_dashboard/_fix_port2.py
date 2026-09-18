# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Middlewares\Third_Party\FreeRTOS\Source\portable\RVDS\ARM_CM4F\port.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')

# 修复 xPortStartScheduler：签名后必须有 {
old = '''BaseType_t xPortStartScheduler( void )
	extern void debug_printf(const char *fmt, ...);
	debug_printf("[DBG] XPS enter");
{'''
new = '''BaseType_t xPortStartScheduler( void )
{
	extern void debug_printf(const char *fmt, ...);
	debug_printf("[DBG] XPS enter");'''
assert old in t, 'anchor not found'
t = t.replace(old, new, 1)
open(p, 'wb').write(t.encode('utf-8'))
print('fixed')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode('utf-8', errors='replace')
lines2 = t2.splitlines()
for i, l in enumerate(lines2, start=1):
    if 'xPortStartScheduler' in l or 'XPS enter' in l or ('debug_printf' in l and 300 < i < 330):
        print(f'{i}: {l}')
