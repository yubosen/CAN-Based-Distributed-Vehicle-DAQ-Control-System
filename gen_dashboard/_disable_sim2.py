# -*- coding: utf-8 -*-
import sys, io, re
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\Core\Src\freertos.c'
raw = open(p, 'rb').read()
t = raw.decode('utf-8', errors='replace')
lines = t.splitlines()
out = []
i = 0
changed = 0

while i < len(lines):
    l = lines[i]
    # 锚点1：模拟兜底块（纯代码）
    if 'if (HAL_GetTick() - last_rx > 2000)' in l:
        # 向后找完整块 { car_simulate(sim_t); sim_t += 0.02f; }
        j = i
        depth = 0
        start = i
        while j < len(lines):
            depth += lines[j].count('{') - lines[j].count('}')
            if depth == 0 and j > start:
                break
            j += 1
        # 注释掉整块（含前面的注释行）
        out.append('    /* \u6a21\u62df\u6570\u636e\u515c\u5e95\u5df2\u6309\u7528\u6237\u8981\u6c42\u5c4f\u853d\uff08\u533a\u5206\u771f\u5b9e CAN \u4e0e\u8f6f\u4ef6\u6a21\u62df\uff09\uff1b\u9700\u6062\u590d\u65f6\u53d6\u6d88\u4e0b\u65b9\u6ce8\u91ca */')
        out.append('    /*')
        for k in range(start, j + 1):
            out.append(lines[k])
        out.append('    */')
        changed += 1
        i = j + 1
        continue
    # 锚点2：sim_t 变量声明（含中文注释，用前缀匹配）
    if 'static float sim_t = 0;' in l:
        indent = l[:len(l) - len(l.lstrip())]
        out.append(indent + '/* static float sim_t = 0;  \u6a21\u62df\u6570\u636e\u5df2\u5c4f\u853d */')
        changed += 1
        i += 1
        continue
    out.append(l)
    i += 1

open(p, 'wb').write('\n'.join(out).encode('utf-8'))
print('changed:', changed)

# 验证
t2 = io.open(p, encoding='utf-8', errors='replace').read()
for i, l in enumerate(t2.splitlines(), start=1):
    if 135 <= i <= 190:
        print(f'{i}: {l}')
