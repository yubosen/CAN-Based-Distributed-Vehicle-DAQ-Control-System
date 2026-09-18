# -*- coding: utf-8 -*-
"""检查 LVGL 字库 my_font_16 覆盖 vs 界面用到字符，找出缺失字符"""
import io, re, glob, os

# ========== 1. 解析字库 my_font_16.c 的 -r 字符范围 ==========
font_p = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\my_fonts\my_font_16.c"
head = io.open(font_p, encoding="utf-8", errors="replace").read(2000)

# 找 -r 参数行
m = re.search(r"-r\s+([0-9A-Fx,\-]+)", head)
assert m, "未找到 -r 参数"
rng = m.group(1)
print("字库 -r 参数:", rng)

font_chars = set()
for part in rng.split(","):
    part = part.strip()
    if "-" in part:
        a, b = part.split("-")
        start = int(a, 16)
        end = int(b, 16)
        for cp in range(start, end + 1):
            if 0x20 <= cp <= 0x7E or 0x4E00 <= cp <= 0x9FFF:
                font_chars.add(cp)
    else:
        cp = int(part, 16)
        if 0x20 <= cp <= 0x7E or 0x4E00 <= cp <= 0x9FFF:
            font_chars.add(cp)

print("字库汉字数:", sum(1 for c in font_chars if c > 0x7E))
font_han = {c for c in font_chars if 0x4E00 <= c <= 0x9FFF}

# ========== 2. 扫描 UI 源文件提取用到字符 ==========
ui_dir = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui"
srcs = glob.glob(os.path.join(ui_dir, "*.c")) + glob.glob(os.path.join(ui_dir, "*.h"))
# 排除字库自身
srcs = [s for s in srcs if "my_font" not in s]

used_chars = set()   # 界面用到的所有字符（码点）
used_in_str = {}     # 字符 -> 出现的文件

def decode(s):
    """尝试 UTF-8 严格解码，失败用 GBK"""
    try:
        return s.decode("utf-8")
    except UnicodeDecodeError:
        return s.decode("gbk", errors="replace")

for p in srcs:
    raw = open(p, "rb").read()
    # 跳过注释：粗略按行处理，去掉 // 和 /* */ 注释
    text = decode(raw)
    # 去掉行注释
    text = re.sub(r"//[^\n]*", "", text)
    # 去掉块注释
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    for ch in text:
        cp = ord(ch)
        if cp == 0x20 or cp == 0xE5:  # 0xE5 是 GBK 解码残渣，跳过
            continue
        if 0x20 <= cp <= 0x7E or 0x4E00 <= cp <= 0x9FFF:
            if cp not in used_in_str:
                used_in_str[cp] = os.path.basename(p)
            used_chars.add(cp)

# ========== 3. 找缺失 ==========
used_han = {c for c in used_chars if 0x4E00 <= c <= 0x9FFF}
missing_han = sorted(used_han - font_han)

print("\n界面用到汉字数:", len(used_han))
print("字库已有汉字数:", len(font_han))
print("\n===== 缺失汉字（字库没有，界面在用）=====")
if missing_han:
    for cp in missing_han:
        print("  U+%04X %s  (出现于 %s)" % (cp, chr(cp), used_in_str.get(cp, "?")))
else:
    print("  无缺失")

# ========== 4. 顺带检查特殊符号（℃ % / . 等） ==========
specials = "℃%%.:/+-×÷→≈≥≤"
for s in specials:
    if ord(s) > 0x7E and ord(s) not in font_chars:
        print("  特殊符号缺失: %r U+%04X" % (s, ord(s)))

print("\n===== 字库中未被使用的汉字（可清理提示）=====")
unused = sorted(font_han - used_han)
print("  未使用数量:", len(unused))
if unused:
    print("  " + "".join(chr(c) for c in unused))
