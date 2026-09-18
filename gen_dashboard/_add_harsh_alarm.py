# -*- coding: utf-8 -*-
"""dashboard_alarm.c：alarm_check 加急刹/急加速检测（纯代码锚点）"""
import io

p = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_alarm.c"

with open(p, "rb") as f:
    raw = f.read()
enc = "utf-8"
s = raw.decode(enc)
s = s.replace("\r\n", "\n")

anchor = "    if (has_alarm)"
assert s.count(anchor) == 1, "锚点匹配失败: %r" % anchor

insert = """    /* 7. 急刹车检测（F103 上传标志位） */
    if (g_car.ev_harsh_brake)
    {
        snprintf(msg, sizeof(msg), "急刹车!请保持车距!");
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xff4444));
        has_alarm = true;
    }

    /* 8. 急加速检测（F103 上传标志位） */
    if (g_car.ev_harsh_accel)
    {
        snprintf(msg, sizeof(msg), "急加速!注意行车安全");
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xffaa00));
        has_alarm = true;
    }

""" + anchor

s = s.replace(anchor, insert)
s = s.replace("\n", "\r\n")

with io.open(p, "w", encoding=enc, newline="") as f:
    f.write(s)
print("dashboard_alarm.c OK")
