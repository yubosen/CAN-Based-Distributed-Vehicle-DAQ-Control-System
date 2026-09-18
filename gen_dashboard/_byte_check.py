# -*- coding: utf-8 -*-
"""精确检查关键文件里中文字符串的原始字节"""
import io, re

def show_bytes(fname, label, pattern):
    raw = open(fname, "rb").read()
    # 找包含中文的行
    for i, line in enumerate(raw.split(b"\n")):
        if pattern in line:
            # 找字符串字面量段
            print("=== %s | %s ===" % (label, fname.split("\\")[-1]))
            print("行 %d 原始字节:" % (i + 1))
            # 打印含中文的片段（前后各 40 字节）
            for m in re.finditer(rb'[^\x00-\x7f]+', line):
                seg = line[max(0, m.start()-15):m.end()+15]
                print("  ", seg.hex(" "))
                # 尝试解码
                for enc in ("gbk", "utf-8"):
                    try:
                        print("   %s 解码: %r" % (enc, seg.decode(enc)))
                    except UnicodeDecodeError as e:
                        print("   %s 解码失败: %s" % (enc, e))
            return
    print("=== %s | %s : 未找到 %r ===" % (label, fname.split("\\")[-1], pattern))

base = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui"
# dashboard_main.c 的 tab 按钮文字
show_bytes(base + r"\dashboard_main.c", "tab按钮", b'btn_texts')
# dashboard_alarm.c 的弹窗文字
show_bytes(base + r"\dashboard_alarm.c", "超速警告", b'\xb3\xac\xcb\xd9')  # GBK 超速
show_bytes(base + r"\dashboard_alarm.c", "告警标题", b'label_set_text(title')
# dashboard_env.c（GBK 版）的温度
show_bytes(base + r"\dashboard_env.c", "车内温度", b'\xb3\xb5\xc4\xda')
# car_dashboard.h
show_bytes(base + r"\car_dashboard.h", "注释", b'\xc6\xfb\xb3\xb5')
