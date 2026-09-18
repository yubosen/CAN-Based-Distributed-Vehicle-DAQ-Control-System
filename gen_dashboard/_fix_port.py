# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Middlewares\Third_Party\FreeRTOS\Source\portable\RVDS\ARM_CM4F\port.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.splitlines()

# 修复：把误插的 extern/debug_printf 从签名后移到 { 后
out = []
removed = 0
for i, l in enumerate(lines):
    if l.strip() == 'extern void debug_printf(const char *fmt, ...);' and removed == 0:
        removed += 1
        continue  # 跳过第一个（错误位置的）
    out.append(l)
lines = out

# 现在在 'BaseType_t xPortStartScheduler( void )' 后的 '{' 后面插入
new_lines = []
for i, l in enumerate(lines):
    new_lines.append(l)
    if l.strip() == 'BaseType_t xPortStartScheduler( void )':
        # 找下一个非空行，必须是 {
        j = i + 1
        while j < len(lines) and lines[j].strip() == '':
            j += 1
        if j < len(lines) and lines[j].strip() == '{':
            new_lines.append('\textern void debug_printf(const char *fmt, ...);')
            new_lines.append('\tdebug_printf("[DBG] XPS enter");')

open(p, 'wb').write('\n'.join(new_lines).encode('utf-8'))
print('修复完成')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode('utf-8', errors='replace')
lines2 = t2.splitlines()
for i, l in enumerate(lines2, start=1):
    if 'xPortStartScheduler' in l or 'XPS enter' in l or 'debug_printf' in l and i < 330:
        print(f'{i}: {l}')
