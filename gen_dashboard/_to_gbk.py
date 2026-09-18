# -*- coding: utf-8 -*-
"""dashboard_env.c / dashboard_xiaozhi.c：UTF-8 -> GBK（Keil armcc 要求 GBK 源文件）"""
import io

for p in [
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_env.c",
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_xiaozhi.c",
]:
    s = io.open(p, encoding="utf-8").read()
    s = s.replace("\r\n", "\n").replace("\n", "\r\n")
    with io.open(p, "w", encoding="gbk", newline="") as f:
        f.write(s)
    print(p.split("\\")[-1], "-> GBK OK")

# 验证 GBK 可解码（无非法序列）
for p in [
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_env.c",
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_xiaozhi.c",
]:
    raw = open(p, "rb").read()
    raw.decode("gbk")
    print(p.split("\\")[-1], "GBK 解码验证 OK")
