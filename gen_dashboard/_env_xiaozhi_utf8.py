# -*- coding: utf-8 -*-
"""env/xiaozhi：GBK -> UTF-8（与老文件字符串编码一致，LVGL 按 UTF-8 渲染）
   同时把 GBK 下必报错的高危符号替换为 ASCII 等价物
   ℃ -> C(后接空格/引号安全), … -> ..., ！-> !, ，-> ,  → 均在字符串内替换"""
import io, re

def decode_best(raw):
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        return raw.decode("gbk")

for name, replace_syms in [
    (r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_env.c", True),
    (r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_xiaozhi.c", True),
]:
    raw = open(name, "rb").read()
    s = decode_best(raw)          # 当前是 GBK，按 GBK 解码回正常中文
    if replace_syms:
        # 字符串内高危符号 -> ASCII（保留可读性）
        s = s.replace("\u2103", " C")      # ℃ -> " C"（如 "25.3 C"）
        s = s.replace("\u2026", "...")      # … -> ...
        s = s.replace("\uff01", "!")        # ！-> !
        s = s.replace("\uff0c", ",")        # ，-> ,
    out = s.replace("\r\n", "\n").replace("\n", "\r\n")
    with io.open(name, "w", encoding="utf-8", newline="") as f:
        f.write(out)
    print(name.split("\\")[-1], "-> UTF-8 OK, 符号已替换")

# 验证：全 ASCII 化检查字符串里的非 ASCII 只剩汉字
for name in [
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_env.c",
    r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_xiaozhi.c",
]:
    s = io.open(name, encoding="utf-8").read()
    non_han = sorted({c for c in s if ord(c) > 0x7F and not (0x4E00 <= ord(c) <= 0x9FFF)})
    print(name.split("\\")[-1], "剩余非ASCII非汉字:", ["U+%04X %s" % (ord(c), c) for c in non_han])
