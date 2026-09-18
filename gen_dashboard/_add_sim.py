# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\freertos.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')

# 1. 变量区加 last_rx / sim_t
old = '''  uint16_t hb = 0;          /* \u5fc3\u8df3\u8ba1\u6570 */

  debug_printf("[DBG] can task enter");'''
new = '''  uint16_t hb = 0;          /* \u5fc3\u8df3\u8ba1\u6570 */
  static uint32_t last_rx = 0;   /* \u4e0a\u6b21\u6536\u5230\u6709\u6548 0x7E8 \u54cd\u5e94\u7684\u65f6\u95f4\u6233 */
  static float sim_t = 0;        /* \u6a21\u62df\u9a7e\u9a76\u65f6\u95f4\u7d2f\u8ba1(\u79d2) */

  debug_printf("[DBG] can task enter");'''
assert old in t, 'var anchor not found'
t = t.replace(old, new, 1)

# 2. 接收解析后记录时间戳
old = '''    /* \u2461 \u8f6e\u8be2\u63a5\u6536\u7f13\u51b2\u533a\uff1a\u89e3\u6790 0x7E8 \u54cd\u5e94\u5e27 -> \u66f4\u65b0 g_car */
    while (CAN_Test_GetRx(&rx_id, rx_data, &rx_dlc))
    {
      obd_parse_frame(rx_id, rx_data, rx_dlc);
    }

    /* \u2462 \u5fc3\u8df3\u65e5\u5fd7 */
    if (++hb >= 50) { hb = 0; debug_printf("[DBG] can running"); }'''
new = '''    /* \u2461 \u8f6e\u8be2\u63a5\u6536\u7f13\u51b2\u533a\uff1a\u89e3\u6790 0x7E8 \u54cd\u5e94\u5e27 -> \u66f4\u65b0 g_car */
    while (CAN_Test_GetRx(&rx_id, rx_data, &rx_dlc))
    {
      obd_parse_frame(rx_id, rx_data, &rx_dlc);
      last_rx = HAL_GetTick();   /* \u6536\u5230\u771f\u5b9e\u6570\u636e\uff0c\u8bb0\u5f55\u65f6\u95f4\u6233 */
    }

    /* \u2462 \u6a21\u62df\u6570\u636e\u515c\u5e95\uff1a2 \u79d2\u6ca1\u6536\u5230\u4e0a\u4f4d\u673a\u54cd\u5e94\u5c31\u81ea\u52a8\u751f\u6210\u9a7e\u9a76\u6570\u636e\uff08\u4eea\u8868\u76d8\u6c38\u8fdc\u52a8\u6001\uff09 */
    if (HAL_GetTick() - last_rx > 2000)
    {
      car_simulate(sim_t);
      sim_t += 0.02f;
    }

    /* \u2463 \u5fc3\u8df3\u65e5\u5fd7 */
    if (++hb >= 50) { hb = 0; debug_printf("[DBG] can running"); }'''
assert old in t, 'loop anchor not found'
t = t.replace(old, new, 1)

open(p, 'wb').write(t.encode('utf-8'))
print('freertos.c updated')

# 验证
t2 = io.open(p, encoding='utf-8', errors='replace').read()
for i, l in enumerate(t2.splitlines(), start=1):
    if 130 <= i <= 185:
        print(f'{i}: {l}')
