# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\lv_conf.h'
raw = open(p, 'rb').read()
try:
    t = raw.decode('utf-8')
    enc = 'utf-8'
except:
    t = raw.decode('gbk', errors='replace')
    enc = 'gbk'
print('enc:', enc)

changes = []
# LV_USE_LOG 1 -> 0
if '#define LV_USE_LOG      1' in t:
    t = t.replace('#define LV_USE_LOG      1', '#define LV_USE_LOG      0', 1)
    changes.append('LV_USE_LOG 1->0')
# LV_USE_ASSERT_NULL 1 -> 0
if '#define LV_USE_ASSERT_NULL          1' in t:
    t = t.replace('#define LV_USE_ASSERT_NULL          1', '#define LV_USE_ASSERT_NULL          0', 1)
    changes.append('LV_USE_ASSERT_NULL 1->0')
# LV_USE_ASSERT_MALLOC 1 -> 0
if '#define LV_USE_ASSERT_MALLOC        1' in t:
    t = t.replace('#define LV_USE_ASSERT_MALLOC        1', '#define LV_USE_ASSERT_MALLOC        0', 1)
    changes.append('LV_USE_ASSERT_MALLOC 1->0')

open(p, 'wb').write(t.encode(enc))
print('changed:', changes)
