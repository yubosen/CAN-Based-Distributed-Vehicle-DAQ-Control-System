# -*- coding: utf-8 -*-
"""替换剩余全角标点（EF BC 开头 UTF-8 在 armcc/GBK 下高危）"""
import io

for name in [
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_env.c",
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_xiaozhi.c",
]:
    s = io.open(name, encoding="utf-8").read()
    s = s.replace("\uff1a", ":").replace("\uff08", "(").replace("\uff09", ")")
    out = s.replace("\r\n", "\n").replace("\n", "\r\n")
    io.open(name, "w", encoding="utf-8", newline="").write(out)
    print(name.split("\\")[-1], "OK")

# 最终验证：非 ASCII 只剩汉字
for name in [
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_env.c",
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_xiaozhi.c",
]:
    s = io.open(name, encoding="utf-8").read()
    non_han = sorted({c for c in s if ord(c) > 0x7F and not (0x4E00 <= ord(c) <= 0x9FFF)})
    print(name.split("\\")[-1], "非ASCII非汉字:", ["U+%04X" % ord(c) for c in non_han])
