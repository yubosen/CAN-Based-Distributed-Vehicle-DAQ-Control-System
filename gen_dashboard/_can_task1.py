# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

# 1. can_obd.h：在函数声明后加 PID 列表声明
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\can_obd.h'
raw = open(p, 'rb').read()
for enc in ('gbk', 'utf-8'):
    try:
        t = raw.decode(enc)
        break
    except:
        continue
print('can_obd.h enc:', enc)

anchor = 'void obd_parse_frame(uint32_t id, const uint8_t *d, uint8_t dlc);'
assert anchor in t, 'anchor not found'
insert = '''
/* \u8f6e\u8be2\u7684 OBD PID \u5217\u8868\uff08\u7531 task_can \u6bcf 200ms \u53d1\u4e00\u4e2a 0x7DF \u8bf7\u6c42\uff09 */
#define OBD_PID_COUNT 6
extern const uint8_t obd_pid_list[OBD_PID_COUNT];'''
t = t.replace(anchor, anchor + insert, 1)
open(p, 'wb').write(t.encode(enc))
print('can_obd.h updated')

# 2. can_obd.c：在 include 后加 PID 列表定义
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\can_obd.c'
raw = open(p, 'rb').read()
for enc in ('gbk', 'utf-8'):
    try:
        t = raw.decode(enc)
        break
    except:
        continue
print('can_obd.c enc:', enc)

anchor = '#include "can_obd.h"'
assert anchor in t, 'anchor not found'
insert = '''

/* \u8f6e\u8be2 PID \u5217\u8868\uff1a\u8f6c\u901f/\u8f66\u901f/\u6c34\u6e29/\u7535\u538b/\u8282\u6c14\u95e8/\u8d1f\u8377 */
const uint8_t obd_pid_list[OBD_PID_COUNT] = {
    PID_ENGINE_RPM, PID_VEHICLE_SPEED, PID_COOLANT_TEMP,
    PID_BATTERY_VOLT, PID_THROTTLE_POS, PID_ENGINE_LOAD
};'''
t = t.replace(anchor, anchor + insert, 1)
open(p, 'wb').write(t.encode(enc))
print('can_obd.c updated')
