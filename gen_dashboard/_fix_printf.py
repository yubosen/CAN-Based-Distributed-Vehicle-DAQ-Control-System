# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Core\Src\freertos.c'
raw = open(p, 'rb').read()
try: t = raw.decode('utf-8')
except: t = raw.decode('gbk', errors='replace')

old = '#include "cmsis_os.h"'
new = '#include "cmsis_os.h"\n#include "stdio.h"'
if 'stdio.h' not in t:
    assert old in t
    t = t.replace(old, new, 1)
    io.open(p, 'w', encoding='utf-8', newline='\n').write(t)
    print('freertos.c: stdio.h added')
else:
    print('freertos.c: stdio.h already present')
