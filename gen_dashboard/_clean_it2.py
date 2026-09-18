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

hf = None
mm = None
for i, l in enumerate(lines):
    if l.strip() == 'void HardFault_Handler(void)' and hf is None:
        hf = i
    if l.strip() == 'void MemManage_Handler(void)':
        mm = i
        break
print('hf:', hf, 'mm:', mm)
assert hf is not None and mm is not None

correct = [
    'void HardFault_Handler(void)',
    '{',
    '  /* USER CODE BEGIN HardFault_IRQn 0 */',
    '  {',
    '    extern void debug_printf(const char *fmt, ...);',
    '    uint32_t psp = 0, msp = 0;',
    '    uint32_t pc = 0, lr = 0;',
    '    psp = __get_PSP();',
    '    msp = __get_MSP();',
    '    /* 从 PSP 异常帧取 PC/LR：帧布局 xPSR,PC,LR,R12,R3,R2,R1,R0 */',
    '    if (psp >= 0x10000000u && psp <= 0x20020000u) {',
    '      uint32_t *sp = (uint32_t *)(psp & ~3u);',
    '      pc = sp[6];',
    '      lr = sp[5];',
    '    }',
    '    debug_printf("\\r\\n[FAULT] HFSR=%x CFSR=%x psp=%x msp=%x pc=%x lr=%x\\r\\n",',
    '                 (unsigned)SCB->HFSR, (unsigned)SCB->CFSR,',
    '                 (unsigned)psp, (unsigned)msp, (unsigned)pc, (unsigned)lr);',
    '  }',
    '  /* USER CODE END HardFault_IRQn 0 */',
    '  while (1)',
    '  {',
    '    /* USER CODE BEGIN W1_HardFault_IRQn 0 */',
    '    /* USER CODE END W1_HardFault_IRQn 0 */',
    '  }',
    '}',
    '',
]

out = lines[:hf] + correct + lines[mm:]
open(p, 'wb').write('\n'.join(out).encode(enc))
print('rewritten clean')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode(enc, errors='replace')
for i, l in enumerate(t2.splitlines(), start=1):
    if 83 <= i <= 125:
        print(f'{i}: {l}')
