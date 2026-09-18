# -*- coding: utf-8 -*-
"""扫描所有 UI 文件的中文字符串编码与 GBK 安全风险"""
import re, glob, os

ui_dir = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui"
files = glob.glob(os.path.join(ui_dir, "*.c")) + glob.glob(os.path.join(ui_dir, "*.h"))
files = [f for f in files if "my_font" not in f]

def find_strs(raw):
    """找 C 字符串字面量字节（简单状态机）"""
    out = []
    i, n = 0, len(raw)
    while i < n:
        if raw[i:i+1] == b'"':
            j = i + 1
            buf = bytearray()
            while j < n:
                if raw[j:j+1] == b'\\':
                    buf += raw[j:j+2]; j += 2; continue
                if raw[j:j+1] == b'"':
                    break
                buf += raw[j:j+1]; j += 1
            out.append(bytes(buf)); i = j + 1
        else:
            i += 1
    return out

def has_non_ascii(b):
    return any(x >= 0x80 for x in b)

for p in files:
    raw = open(p, "rb").read()
    strs = find_strs(raw)
    risky = []   # (字符串, 编码判定, 风险)
    for s in strs:
        if not has_non_ascii(s):
            continue
        # 尝试 UTF-8 / GBK 解码
        enc = None
        try:
            s.decode("utf-8"); enc = "UTF8"
        except UnicodeDecodeError:
            try:
                s.decode("gbk"); enc = "GBK"
            except UnicodeDecodeError:
                enc = "BOTH-FAIL"
        # GBK 安全性：按 GBK 贪心配对，找非法序列
        gbk_safe = True
        try:
            s.decode("gbk")
        except UnicodeDecodeError:
            gbk_safe = False
        risky.append((s[:40].hex(" "), enc, gbk_safe, s[:60]))
    if risky:
        print("=== %s ===" % os.path.basename(p))
        for hexb, enc, safe, prev in risky:
            print("  [%s] GBK安全=%s" % (enc, safe), prev)
