# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\stm32f4xx_it.c'
raw = open(p, 'rb').read()
try:
    t = raw.decode('utf-8')
    enc = 'utf-8'
except:
    t = raw.decode('gbk', errors='replace')
    enc = 'gbk'

lines = t.splitlines()

# 定位 HardFault_Handler 区域（函数签名到其结束）
start = None
for i, l in enumerate(lines):
    if l.strip() == 'void HardFault_Handler(void)':
        start = i
        break

# 找函数结束：从 while(1) 块到最后的 }
end = None
for i in range(start, len(lines)):
    if lines[i].strip() == 'void MemManage_Handler(void)':
        end = i
        break
if end is None:
    end = len(lines)

correct = [
    'void HardFault_Handler(void)',
    '{',
    '  /* USER CODE BEGIN HardFault_IRQn 0 */',
    '  {',
    '    extern void debug_printf(const char *fmt, ...);',
    '    debug_printf("\\r\\n[FAULT] HFSR=%08X CFSR=%08X BFAR=%08X MMFAR=%08X\\r\\n",',
    '                 (unsigned)SCB->HFSR, (unsigned)SCB->CFSR,',
    '                 (unsigned)SCB->BFAR, (unsigned)SCB->MMFAR);',
    '  }',
    '  /* USER CODE END HardFault_IRQn 0 */',
    '  while (1)',
    '  {',
    '    /* USER CODE BEGIN W1_HardFault_IRQn 0 */',
    '    /* USER CODE END W1_HardFault_IRQn 0 */',
    '  }',
    '}',
]

out = lines[:start] + correct + lines[end:]
open(p, 'wb').write('\n'.join(out).encode(enc))
print('rewritten, enc=', enc)

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode(enc, errors='replace')
for i, l in enumerate(t2.splitlines(), start=1):
    if 86 <= i <= 108:
        print(f'{i}: {l}')
