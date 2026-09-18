# -*- coding: utf-8 -*-
# 把 C 文件字符串字面量中的非 ASCII 字符转为 UTF-8 八进制转义（固定 3 位，不与相邻 hex 粘连）
# LVGL 运行时收到 UTF-8 字节正确渲染；armcc 按 GBK 读 ASCII 转义无风险
import sys, re, io

def esc_non_ascii(s):
    """把字符串内容里的非 ASCII 字符转成 UTF-8 八进制转义"""
    out = []
    for ch in s:
        if ord(ch) < 0x80:
            out.append(ch)
        else:
            for b in ch.encode("utf-8"):
                out.append("\\%03o" % b)
    return "".join(out)

def decode_best(raw):
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        return raw.decode("gbk", errors="replace")

def process(path, src_is_gbk=False):
    raw = open(path, "rb").read()
    if src_is_gbk:
        # GBK 文件：字符串和注释都是 GBK
        text = raw.decode("gbk")
    else:
        text = decode_best(raw)

    # 逐字符扫描字符串字面量（状态机，保留注释/代码原样）
    out = []
    i, n = 0, len(text)
    while i < n:
        ch = text[i]
        if ch == '"':
            # 字符串开始
            j = i + 1
            buf = []
            while j < n:
                c = text[j]
                if c == '\\':
                    buf.append(c)
                    if j + 1 < n:
                        buf.append(text[j + 1])
                    j += 2
                    continue
                if c == '"':
                    break
                buf.append(c)
                j += 1
            inner = "".join(buf)
            out.append('"' + esc_non_ascii(inner) + '"')
            i = j + 1 if j < n else n
        else:
            out.append(ch)
            i += 1

    result = "".join(out)
    # 统一 CRLF
    result = result.replace("\r\n", "\n").replace("\n", "\r\n")
    # 输出 UTF-8（代码+转义为 ASCII，注释按原编码转换后 UTF-8）
    with io.open(path, "w", encoding="utf-8", newline="") as f:
        f.write(result)
    print("OK:", path.split("\\")[-1])

for p in sys.argv[1:]:
    gbk = "touch_calibrate" in p
    process(p, src_is_gbk=gbk)
