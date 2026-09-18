# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\can_obd.c'
raw = open(p, 'rb').read()
for enc in ('gbk', 'utf-8'):
    try:
        t = raw.decode(enc)
        break
    except:
        continue
print('enc:', enc)

# 修正 PID 位置：d[1] -> d[2]，数据偏移 +1
old = '''void obd_parse_frame(uint32_t id, const uint8_t *d, uint8_t dlc)
{
    uint8_t pid;

    /* \u53ea\u5904\u7406 ECU \u6807\u51c6\u54cd\u5e94\u5e27 0x7E8 */
    if (id != OBD_RESPONSE_ID) return;
    /* \u6570\u636e\u6700\u5c11\u8981\u6c42: \u6a21\u5f0f + PID + 1 \u5b57\u8282\u6570\u636e */
    if (dlc < 3) return;

    pid = d[1];   /* \u6570\u636e\u7b2c 2 \u5b57\u8282\u4e3a PID */

    switch (pid)
    {
    case PID_ENGINE_RPM:      /* 0x0C \u53d1\u52a8\u673a\u8f6c\u901f: (A*256+B)/4 */
        g_car.rpm = (float)(((uint16_t)d[2] << 8) | d[3]) / 4.0f;
        break;

    case PID_VEHICLE_SPEED:   /* 0x0D \u8f66\u901f: A */
        g_car.speed = (float)d[2];
        break;

    case PID_COOLANT_TEMP:    /* 0x05 \u51b7\u5374\u6db2\u6e29\u5ea6: A-40 */
        g_car.temp = (float)d[2] - 40.0f;
        break;

    case PID_BATTERY_VOLT:    /* 0x42 \u7535\u6c60\u7535\u538b: A/4 */
        g_car.voltage = (float)d[2] / 4.0f;
        break;

    case PID_THROTTLE_POS:    /* 0x11 \u8282\u6c14\u95e8\u5f00\u5ea6: A*100/255 */
        g_car.throttle = (float)d[2] * 100.0f / 255.0f;
        break;

    case PID_ENGINE_LOAD:     /* 0x04 \u53d1\u52a8\u673a\u8d1f\u8377: A*100/255 */
        g_car.engine_load = (float)d[2] * 100.0f / 255.0f;
        break;

    case PID_OIL_TEMP:        /* 0x5C \u673a\u6cb9\u6e29\u5ea6: A-40 */
        g_car.oil_temp = (float)d[2] - 40.0f;
        break;

    default:
        /* \u672a\u652f\u6301\u7684 PID \u4e0d\u5904\u7406 */
        break;
    }
}'''

new = '''void obd_parse_frame(uint32_t id, const uint8_t *d, uint8_t dlc)
{
    uint8_t pid;

    /* \u53ea\u5904\u7406 ECU \u6807\u51c6\u54cd\u5e94\u5e27 0x7E8 */
    if (id != OBD_RESPONSE_ID) return;
    /* \u6570\u636e\u6700\u5c11\u8981\u6c42: \u5b57\u8282\u6570 + \u6a21\u5f0f\u56de\u663e(41) + PID + 1 \u5b57\u8282\u6570\u636e */
    if (dlc < 4) return;

    /* \u6807\u51c6 OBD \u54cd\u5e94\u5e27\u683c\u5f0f: d[0]=\u5b57\u8282\u6570, d[1]=0x41(\u6a21\u5f0f\u56de\u663e),
     * d[2]=PID, d[3..]=\u6570\u636e */
    pid = d[2];

    switch (pid)
    {
    case PID_ENGINE_RPM:      /* 0x0C \u53d1\u52a8\u673a\u8f6c\u901f: (A*256+B)/4 */
        g_car.rpm = (float)(((uint16_t)d[3] << 8) | d[4]) / 4.0f;
        break;

    case PID_VEHICLE_SPEED:   /* 0x0D \u8f66\u901f: A */
        g_car.speed = (float)d[3];
        break;

    case PID_COOLANT_TEMP:    /* 0x05 \u51b7\u5374\u6db2\u6e29\u5ea6: A-40 */
        g_car.temp = (float)d[3] - 40.0f;
        break;

    case PID_BATTERY_VOLT:    /* 0x42 \u7535\u6c60\u7535\u538b: A/4 */
        g_car.voltage = (float)d[3] / 4.0f;
        break;

    case PID_THROTTLE_POS:    /* 0x11 \u8282\u6c14\u95e8\u5f00\u5ea6: A*100/255 */
        g_car.throttle = (float)d[3] * 100.0f / 255.0f;
        break;

    case PID_ENGINE_LOAD:     /* 0x04 \u53d1\u52a8\u673a\u8d1f\u8377: A*100/255 */
        g_car.engine_load = (float)d[3] * 100.0f / 255.0f;
        break;

    case PID_OIL_TEMP:        /* 0x5C \u673a\u6cb9\u6e29\u5ea6: A-40 */
        g_car.oil_temp = (float)d[3] - 40.0f;
        break;

    default:
        /* \u672a\u652f\u6301\u7684 PID \u4e0d\u5904\u7406 */
        break;
    }
}'''

assert old in t, 'anchor not found'
t = t.replace(old, new, 1)
open(p, 'wb').write(t.encode(enc))
print('can_obd.c fixed')
