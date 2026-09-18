# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\freertos.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')

# 1. 屏蔽模拟数据兜底块（注释保留，方便恢复）
old = '''    /* \u2463 \u6a21\u62df\u6570\u636e\u515c\u5e95\uff1a2 \u79d2\u6ca1\u6536\u5230\u4e0a\u4f4d\u673a\u54cd\u5e94\u5c31\u81ea\u52a8\u751f\u6210\u9a7e\u9a76\u6570\u636e\uff08\u4eea\u8868\u76d8\u6c38\u8fdc\u52a8\u6001\uff09 */
    if (HAL_GetTick() - last_rx > 2000)
    {
      car_simulate(sim_t);
      sim_t += 0.02f;
    }

    /* \u2463 \u5fc3\u8df3\u65e5\u5fd7 */'''
new = '''    /* \u2463 \u6a21\u62df\u6570\u636e\u515c\u5e95\uff1a\u5df2\u6309\u7528\u6237\u8981\u6c42\u5c4f\u853d\uff08\u4ee5\u4fbf\u533a\u5206\u771f\u5b9e CAN \u4e0e\u8f6f\u4ef6\u6a21\u62df\uff09
     * \u5982\u9700\u6062\u590d\uff0c\u53d6\u6d88\u4e0b\u9762\u6ce8\u91ca\u5373\u53ef */
    /*
    if (HAL_GetTick() - last_rx > 2000)
    {
      car_simulate(sim_t);
      sim_t += 0.02f;
    }
    */

    /* \u2464 \u5fc3\u8df3\u65e5\u5fd7 */'''
assert old in t, 'sim block anchor not found'
t = t.replace(old, new, 1)

# 2. sim_t 变量声明注释掉（避免未使用警告）
old = '''  uint16_t hb = 0;          /* \u5fc3\u8df3\u8ba1\u6570 */
  static uint32_t last_rx = 0;   /* \u4e0a\u6b21\u6536\u5230\u6709\u6548 0x7E8 \u54cd\u5e94\u7684\u65f6\u95f4\u6233 */
  static float sim_t = 0;        /* \u6a21\u62df\u9a7e\u9a76\u65f6\u95f4\u7d2f\u8ba1(\u79d2) */'''
new = '''  uint16_t hb = 0;          /* \u5fc3\u8df3\u8ba1\u6570 */
  static uint32_t last_rx = 0;   /* \u4e0a\u6b21\u6536\u5230\u6709\u6548 0x7E8 \u54cd\u5e94\u7684\u65f6\u95f4\u6233 */
  /* static float sim_t = 0;  \u6a21\u62df\u6570\u636e\u5df2\u5c4f\u853d */'''
assert old in t, 'sim_t anchor not found'
t = t.replace(old, new, 1)

open(p, 'wb').write(t.encode('utf-8'))
print('freertos.c updated (sim disabled)')

# 验证
t2 = io.open(p, encoding='utf-8', errors='replace').read()
for i, l in enumerate(t2.splitlines(), start=1):
    if 130 <= i <= 190:
        print(f'{i}: {l}')
