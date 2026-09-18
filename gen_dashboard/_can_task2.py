# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\freertos.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.splitlines()

# include can_obd.h
out = []
for l in lines:
    out.append(l)
    if l.strip() == '#include "can_test.h"':
        out.append('#include "ui/can_obd.h"')
lines = out

# 找 task_can 函数区间：`__weak void task_can` 到 `/* USER CODE END task_can */`
start = None
end = None
for i, l in enumerate(lines):
    if '__weak void task_can(void *argument)' in l:
        start = i
    if start is not None and 'USER CODE END task_can' in l:
        end = i
        break
print('task_can region:', start, end)
assert start is not None and end is not None

new_body = [
'  /* USER CODE BEGIN task_can */',
'  uint32_t tick = 0;        /* 20ms \u8ba1\u6570 */',
'  uint8_t  pid_idx = 0;     /* \u5f53\u524d\u8f6e\u8be2\u5230\u54ea\u4e2a PID */',
'  uint32_t rx_id;',
'  uint8_t  rx_data[8];',
'  uint8_t  rx_dlc;',
'  uint16_t hb = 0;          /* \u5fc3\u8df3\u8ba1\u6570 */',
'',
'  debug_printf("[DBG] can task enter");',
'',
'  /* CAN OBD \u8f6e\u8be2\u4e3b\u903b\u8f91\uff08\u4ee5\u4e0b\u6bcf 20ms \u5faa\u73af\u4e00\u6b21\uff09\uff1a',
'   *  \u2460 \u6bcf 200ms \u53d1\u4e00\u5e27 0x7DF \u8bf7\u6c42\uff08\u8f6e\u8be2 6 \u4e2a PID\uff09',
'   *  \u2461 \u8f6e\u8be2\u63a5\u6536\u7f13\u51b2\u533a\uff0c\u89e3\u6790 ECU \u54cd\u5e94 0x7E8 \u66f4\u65b0 g_car',
'   *  \u2462 \u5fc3\u8df3\u65e5\u5fd7\uff08\u8c03\u8bd5\u7528\uff0c\u6bcf 1s \u4e00\u6761\uff09 */',
'  for(;;)',
'  {',
'    osDelay(20);',
'    tick++;',
'',
'    /* \u2460 \u6bcf 200ms \u53d1\u9001 0x7DF OBD \u8bf7\u6c42\u5e27 */',
'    if ((tick % 10) == 0)',
'    {',
'      uint8_t frame[8];',
'      uint8_t pid = obd_pid_list[pid_idx];',
'      /* OBD-II \u6807\u51c6\u8bf7\u6c42\u5e27: 02 01 PID 00 00 00 00 00 */',
'      frame[0] = 0x02; frame[1] = 0x01; frame[2] = pid;',
'      frame[3] = frame[4] = frame[5] = frame[6] = frame[7] = 0x00;',
'      CAN_Test_Send(OBD_REQUEST_ID, frame, 8);',
'      pid_idx = (pid_idx + 1) % OBD_PID_COUNT;',
'    }',
'',
'    /* \u2461 \u8f6e\u8be2\u63a5\u6536\u7f13\u51b2\u533a\uff1a\u89e3\u6790 0x7E8 \u54cd\u5e94\u5e27 -> \u66f4\u65b0 g_car */',
'    while (CAN_Test_GetRx(&rx_id, rx_data, &rx_dlc))',
'    {',
'      obd_parse_frame(rx_id, rx_data, rx_dlc);',
'    }',
'',
'    /* \u2462 \u5fc3\u8df3\u65e5\u5fd7 */',
'    if (++hb >= 50) { hb = 0; debug_printf("[DBG] can running"); }',
'  }',
]

out = lines[:start] + new_body + ['  /* USER CODE END task_can */'] + lines[end+1:]
open(p, 'wb').write('\n'.join(out).encode('utf-8'))
print('freertos.c task_can updated')

# 验证
t2 = io.open(p, encoding='utf-8', errors='replace').read()
for i, l in enumerate(t2.splitlines(), start=1):
    if 125 <= i <= 185:
        print(f'{i}: {l}')
