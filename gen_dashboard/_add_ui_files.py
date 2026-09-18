# -*- coding: utf-8 -*-
"""uvprojx 加入 dashboard_env.c / dashboard_xiaozhi.c（保持无 BOM）"""
import io

p = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\MDK-ARM\gen_dashboard.uvprojx"

with open(p, "rb") as f:
    raw = f.read()
enc = "utf-8"
s = raw.decode(enc)
s = s.replace("\r\n", "\n")

anchor = """            <File>
              <FileName>dashboard_alarm.c</FileName>
              <FileType>1</FileType>
              <FilePath>../ui/dashboard_alarm.c</FilePath>
            </File>"""

assert s.count(anchor) == 1, "anchor 匹配失败"

insert = anchor + """
            <File>
              <FileName>dashboard_env.c</FileName>
              <FileType>1</FileType>
              <FilePath>../ui/dashboard_env.c</FilePath>
            </File>
            <File>
              <FileName>dashboard_xiaozhi.c</FileName>
              <FileType>1</FileType>
              <FilePath>../ui/dashboard_xiaozhi.c</FilePath>
            </File>"""

s = s.replace(anchor, insert)
s = s.replace("\n", "\r\n")

# 写回：UTF-8 无 BOM
with open(p, "wb") as f:
    f.write(s.encode("utf-8"))
print("uvprojx OK")
