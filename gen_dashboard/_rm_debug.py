# -*- coding: utf-8 -*-
import sys, io, os
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'

# 1. main.c 移除 touch_debug
p = root + r'\Core\Src\main.c'
t = io.open(p, encoding='gbk').read()
t = t.replace('#include "ui/touch_debug.h"\n', '', 1)
t = t.replace('  touch_debug_start();    /* 屏幕左上角显示触摸坐标（调试用） */\n', '', 1)
io.open(p, 'w', encoding='gbk', newline='\n').write(t)
print('main.c: touch_debug removed')

# 2. uvprojx 移除 touch_debug.c
p = root + r'\MDK-ARM\gen_dashboard.uvprojx'
u = io.open(p, encoding='utf-8').read()
block = ('            <File>\n'
         '              <FileName>touch_debug.c</FileName>\n'
         '              <FileType>1</FileType>\n'
         '              <FilePath>../ui/touch_debug.c</FilePath>\n'
         '            </File>\n')
if 'touch_debug.c' in u:
    u = u.replace(block, '', 1)
    io.open(p, 'w', encoding='utf-8', newline='\n').write(u)
    print('uvprojx: touch_debug.c removed')
else:
    print('uvprojx: touch_debug.c not found')

# 3. 删除 touch_debug 文件
for f in [r'ui\touch_debug.c', r'ui\touch_debug.h']:
    fp = root + '\\' + f
    if os.path.exists(fp):
        os.remove(fp)
        print('deleted', f)

# 验证
t2 = io.open(root + r'\Core\Src\main.c', encoding='gbk').read()
print('main has touch_debug:', 'touch_debug' in t2)
u2 = io.open(root + r'\MDK-ARM\gen_dashboard.uvprojx', encoding='utf-8').read()
print('uvprojx has touch_debug:', 'touch_debug' in u2)
