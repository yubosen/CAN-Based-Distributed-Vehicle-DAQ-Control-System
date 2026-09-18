# -*- coding: utf-8 -*-
"""dashboard_main.c：3 tab -> 5 tab 导航改造（纯代码锚点，不动乱码注释）"""
import io

p = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_main.c"

with open(p, "rb") as f:
    raw = f.read()
enc = "utf-8"
s = raw.decode(enc)
s = s.replace("\r\n", "\n")

def rep(old, new):
    global s
    cnt = s.count(old)
    assert cnt == 1, "匹配 %d 次: %r" % (cnt, old[:70])
    s = s.replace(old, new)

# 1. tab 按钮文字 3 -> 5
rep('const char *btn_texts[] = {"仪表", "驾驶", "告警"};',
    'const char *btn_texts[] = {"仪表", "驾驶", "环境", "告警", "小志"};')

# 2. tab 循环次数（create_tab_buttons 里的，带 btn_texts 上下文）
rep('''    const char *btn_texts[] = {"仪表", "驾驶", "环境", "告警", "小志"};

    for (int i = 0; i < 3; i++)''',
'''    const char *btn_texts[] = {"仪表", "驾驶", "环境", "告警", "小志"};

    for (int i = 0; i < 5; i++)''')

# 3. 按钮尺寸 90x28 -> 58x26
rep("        lv_obj_set_size(btn_tab[i], 90, 28);",
    "        lv_obj_set_size(btn_tab[i], 58, 26);")

# 4. 按钮布局间距：5 个均分（320 宽，58x5+间距）
rep("        lv_obj_align(btn_tab[i], LV_ALIGN_BOTTOM_MID, (i - 1) * 100, -3);",
    "        lv_obj_align(btn_tab[i], LV_ALIGN_BOTTOM_MID, (i - 2) * 64, -3);")

# 5. btn_tab_event_cb 分支加 2 个
rep('''    if (btn == btn_tab[0])
        dashboard_switch_page(PAGE_DASHBOARD);
    else if (btn == btn_tab[1])
        dashboard_switch_page(PAGE_DRIVING);
    else if (btn == btn_tab[2])
        dashboard_switch_page(PAGE_ALARM);
}''',
'''    if (btn == btn_tab[0])
        dashboard_switch_page(PAGE_DASHBOARD);
    else if (btn == btn_tab[1])
        dashboard_switch_page(PAGE_DRIVING);
    else if (btn == btn_tab[2])
        dashboard_switch_page(PAGE_ENV);
    else if (btn == btn_tab[3])
        dashboard_switch_page(PAGE_ALARM);
    else if (btn == btn_tab[4])
        dashboard_switch_page(PAGE_XIAOZHI);
}''')

# 6. dashboard_switch_page 的循环（在 g_cur_page = page; 后）
rep('''    g_cur_page = page;

    for (int i = 0; i < 3; i++)''',
'''    g_cur_page = page;

    for (int i = 0; i < 5; i++)''')

# 7. switch 加 PAGE_ENV / PAGE_XIAOZHI
rep('''    case PAGE_DRIVING:
        driving_page_show();
        break;
    case PAGE_ALARM:
        alarm_page_show();
        break;
    default:
        break;''',
'''    case PAGE_DRIVING:
        driving_page_show();
        break;
    case PAGE_ENV:
        env_page_show();
        break;
    case PAGE_ALARM:
        alarm_page_show();
        break;
    case PAGE_XIAOZHI:
        xiaozhi_page_show();
        break;
    default:
        break;''')

s = s.replace("\n", "\r\n")
with io.open(p, "w", encoding=enc, newline="") as f:
    f.write(s)
print("dashboard_main.c OK, 大小:", len(s))
