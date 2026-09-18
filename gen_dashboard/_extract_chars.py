# -*- coding: utf-8 -*-
"""提取界面所有用到的字符全集（汉字+符号），供重新生成字库"""
import io, re, glob, os

ui_dir = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui"
# 额外扫描 touch/other 目录
extra_dirs = [ui_dir,
              r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\can_test"]

def decode(s):
    try:
        return s.decode("utf-8")
    except UnicodeDecodeError:
        return s.decode("gbk", errors="replace")

all_chars = {}   # cp -> file
for d in extra_dirs:
    for p in glob.glob(os.path.join(d, "*.c")) + glob.glob(os.path.join(d, "*.h")):
        if "my_font" in p:
            continue
        raw = open(p, "rb").read()
        text = decode(raw)
        text = re.sub(r"//[^\n]*", "", text)
        text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
        for ch in text:
            cp = ord(ch)
            if cp == 0xE5:  # GBK 解码残渣
                continue
            if cp >= 0x80:
                if cp not in all_chars:
                    all_chars[cp] = os.path.basename(p)

print("===== 界面用到的全部非 ASCII 字符（含符号）=====")
for cp in sorted(all_chars):
    ch = chr(cp)
    if 0x4E00 <= cp <= 0x9FFF:
        tag = "汉字"
    elif cp == 0xFF0C:
        ch = "，"; tag = "全角逗号"
    elif cp == 0xFF1A:
        ch = "："; tag = "全角冒号"
    elif cp == 0x2103:
        ch = "℃"; tag = "摄氏度"
    else:
        tag = "符号"
    print("  U+%04X %s  <%s>  (%s)" % (cp, ch, tag, all_chars[cp]))

# 输出用于 -r 参数的全部码点（按需去重排序，16进制）
cps = sorted(all_chars)
r = ",".join("0x%X" % c for c in cps)
print("\n===== -r 附加码点（除 0x20-0x7F）=====")
print(r)
print("\n总数(非ASCII):", len(cps))

# ========== 检查字体引用 ==========
print("\n===== 各文件字体引用 =====")
for p in glob.glob(os.path.join(ui_dir, "*.c")):
    raw = open(p, "rb").read()
    text = decode(raw)
    for m in re.finditer(r"my_font_\d+|lv_font_[a-z0-9_]+", text):
        print(" ", os.path.basename(p), "->", m.group(0))
