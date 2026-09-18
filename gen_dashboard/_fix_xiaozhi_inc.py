# -*- coding: utf-8 -*-
import io
p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_xiaozhi.c'
s = io.open(p, encoding='utf-8').read()
old = '#include "car_dashboard.h"\n#include "can_obd.h"\n#include "my_fonts/my_font_16.h"'
new = old + '\n\n#include <string.h>\n#include <stdint.h>'
assert s.count(old) == 1
s = s.replace(old, new)
io.open(p, 'w', encoding='utf-8', newline='').write(s)
print('xiaozhi includes OK')
