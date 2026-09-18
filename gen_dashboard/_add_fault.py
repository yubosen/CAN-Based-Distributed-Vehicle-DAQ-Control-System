# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\stm32f4xx_it.c'
raw = open(p, 'rb').read()
# 尝试 utf-8 / gbk
try:
    t = raw.decode('utf-8')
    enc = 'utf-8'
except:
    t = raw.decode('gbk', errors='replace')
    enc = 'gbk'
print('encoding:', enc)

lines = t.splitlines()
out = []
for i, l in enumerate(lines):
    out.append(l)
    if l.strip() == 'void HardFault_Handler(void)':
        # 找下一个 '{' 行
        j = i + 1
        while j < len(lines) and lines[j].strip() == '':
            j += 1
        if j < len(lines) and lines[j].strip() == '{':
            out.append('  /* USER CODE BEGIN HardFault_IRQn 0 */')
            out.append('  {')
            out.append('    extern void debug_printf(const char *fmt, ...);')
            out.append('    debug_printf("\\r\\n[FAULT] HFSR=%08X CFSR=%08X BFAR=%08X MMFAR=%08X\\r\\n",')
            out.append('                 (unsigned)SCB->HFSR, (unsigned)SCB->CFSR,')
            out.append('                 (unsigned)SCB->BFAR, (unsigned)SCB->MMFAR);')
            out.append('  }')
            out.append('  /* USER CODE END HardFault_IRQn 0 */')
            # 跳过原来的 USER CODE BEGIN/END 两行（已替换）
            k = j + 1
            while k < len(lines):
                if 'USER CODE BEGIN HardFault_IRQn 0' in lines[k]:
                    k += 1
                    while k < len(lines) and 'USER CODE END HardFault_IRQn 0' not in lines[k]:
                        k += 1
                    # k 指向 END 行，跳过它
                    i = k
                    break
                k += 1

# 重写（保持原编码）
open(p, 'wb').write('\n'.join(out).encode(enc))
print('done')

# 验证
raw2 = open(p, 'rb').read()
t2 = raw2.decode(enc, errors='replace')
for i, l in enumerate(t2.splitlines(), start=1):
    if 'HardFault' in l or 'FAULT' in l:
        print(f'{i}: {l}')
