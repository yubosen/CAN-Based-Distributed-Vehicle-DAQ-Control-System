# -*- coding: utf-8 -*-
"""用 lv_font_conv 生成完整 my_font_16.c（含全部界面字符）"""
import io, re, glob, os, subprocess, sys

LV_FC = r"C:\Users\COLORFUL\AppData\Local\Doubao\User Data\sandbox_runtime\bases\c98c5042338ed152c6f10ecd8591889f\node\lv_font_conv.cmd"

ui_dir = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui"

def decode(s):
    try:
        return s.decode("utf-8")
    except UnicodeDecodeError:
        return s.decode("gbk", errors="replace")

# 1. 提取界面字符全集（同 _extract_chars.py，排除 FEFF）
all_chars = set()
for d in [ui_dir, r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\can_test"]:
    for p in glob.glob(os.path.join(d, "*.c")) + glob.glob(os.path.join(d, "*.h")):
        if "my_font" in p:
            continue
        raw = open(p, "rb").read()
        text = decode(raw)
        text = re.sub(r"//[^\n]*", "", text)
        text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
        for ch in text:
            cp = ord(ch)
            if cp >= 0x80 and cp != 0xE5 and cp != 0xFEFF:
                all_chars.add(cp)

cps = sorted(all_chars)
rng = "0x20-0x7F," + ",".join("0x%X" % c for c in cps)
print("字符码点数:", len(cps))
print("范围:", rng[:120], "...")

# 2. 生成命令（参数与原字库完全一致）
out_tmp = os.path.join(ui_dir, "my_fonts", "my_font_16_new.c")
cmd = [
    LV_FC,
    "--no-compress", "--bpp", "4", "--size", "16",
    "--font", r"C:\Windows\Fonts\simhei.ttf",
    "-r", rng,
    "--format", "lvgl",
    "--lv-font-name", "my_font_16",
    "--force-fast-kern-format",
    "-o", out_tmp,
]
print("\n运行:", " ".join(cmd))
r = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
print("STDOUT:", r.stdout[-1500:] if r.stdout else "(空)")
if r.stderr:
    print("STDERR:", r.stderr[-1500:])
if r.returncode != 0:
    sys.exit("lv_font_conv 失败 rc=%d" % r.returncode)

# 3. 验证新字库
new_head = io.open(out_tmp, encoding="utf-8", errors="replace").read(1200)
m = re.search(r"-r\s+([0-9A-Fx,\-]+)", new_head)
if m:
    in_font = set()
    for part in m.group(1).split(","):
        part = part.strip()
        if "-" in part:
            a, b = part.split("-")
            for cp in range(int(a, 16), int(b, 16) + 1):
                in_font.add(cp)
        else:
            in_font.add(int(part, 16))
    missing = sorted(c for c in cps if c not in in_font)
    print("\n新字库缺失（应无）:", ["%04X" % c for c in missing] if missing else "无")

# 4. 备份旧字库并替换
old = os.path.join(ui_dir, "my_fonts", "my_font_16.c")
bak = os.path.join(ui_dir, "my_fonts", "my_font_16.c.bak")
if not os.path.exists(bak):
    os.replace(old, bak)
os.replace(out_tmp, old)
print("\n已备份旧字库 -> my_font_16.c.bak")
print("已替换新字库 -> my_font_16.c, 大小:", os.path.getsize(old))
