# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

p = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_driving.c'
t = io.open(p, encoding='utf-8', errors='replace').read()
orig = t

# 1. 声明加 label_cur_speed
old = 'static lv_obj_t *label_avg_speed;'
new = 'static lv_obj_t *label_avg_speed;\nstatic lv_obj_t *label_cur_speed;'
assert t.count(old) == 1, 'anchor1'
t = t.replace(old, new, 1)

# 2. driving_analyze 开头累加 driving_time（用纯代码锚点）
old = '''void driving_analyze(void)
{
    /*'''
new = '''void driving_analyze(void)
{
    g_car.driving_time++;   /* total driving seconds +1 per call (1s timer) */
    /*'''
assert t.count(old) == 1, 'anchor2'
t = t.replace(old, new, 1)

# 3. 创建区：重建 label_distance/label_avg_speed 段（纯代码锚点，不含注释行）
old = '''        label_distance = lv_label_create(data_box);
        lv_label_set_text(label_distance, " 0.0\u516c\u91cc");
        lv_obj_set_style_text_color(label_distance, lv_color_hex(0x64748b), 0);
        lv_obj_set_style_text_font(label_distance, &my_font_16, 0);
        lv_obj_align(label_distance, LV_ALIGN_TOP_LEFT, 2, 48);

        label_avg_speed = lv_label_create(data_box);
        lv_label_set_text(label_avg_speed, " 0\u516c\u91cc/\u65f6");
        lv_obj_set_style_text_color(label_avg_speed, lv_color_hex(0x64748b), 0);
        lv_obj_set_style_text_font(label_avg_speed, &my_font_16, 0);
        lv_obj_align(label_avg_speed, LV_ALIGN_TOP_LEFT, 100, 48);'''
new = '''        label_cur_speed = lv_label_create(data_box);
        lv_label_set_text(label_cur_speed, "\u901f\u5ea6:0");
        lv_obj_set_style_text_color(label_cur_speed, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(label_cur_speed, &my_font_16, 0);
        lv_obj_align(label_cur_speed, LV_ALIGN_TOP_LEFT, 2, 46);

        label_avg_speed = lv_label_create(data_box);
        lv_label_set_text(label_avg_speed, "\u5747\u901f:0");
        lv_obj_set_style_text_color(label_avg_speed, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(label_avg_speed, &my_font_16, 0);
        lv_obj_align(label_avg_speed, LV_ALIGN_TOP_LEFT, 100, 46);

        label_distance = lv_label_create(data_box);
        lv_label_set_text(label_distance, " 0.0\u516c\u91cc");
        lv_obj_set_style_text_color(label_distance, lv_color_hex(0x64748b), 0);
        lv_obj_set_style_text_font(label_distance, &my_font_16, 0);
        lv_obj_align(label_distance, LV_ALIGN_TOP_LEFT, 2, 68);'''
assert t.count(old) == 1, 'anchor3'
t = t.replace(old, new, 1)

# 4. label_fatigue 右移（行4右侧）
old = '        lv_obj_align(label_fatigue, LV_ALIGN_TOP_LEFT, 2, 71);'
new = '        lv_obj_align(label_fatigue, LV_ALIGN_TOP_LEFT, 100, 68);'
assert t.count(old) == 1, 'anchor4'
t = t.replace(old, new, 1)

# 5. label_cost 移到行5左侧
old = '        lv_obj_align(label_cost, LV_ALIGN_TOP_LEFT, 100, 71);'
new = '        lv_obj_align(label_cost, LV_ALIGN_TOP_LEFT, 2, 90);'
assert t.count(old) == 1, 'anchor5'
t = t.replace(old, new, 1)

# 6. 刷新：瞬时速度 + 均速 + 公里（纯代码锚点）
old = '''    lv_snprintf(buf, sizeof(buf), " %.1f\u516c\u91cc", g_car.total_distance);
    lv_label_set_text(label_distance, buf);

    lv_snprintf(buf, sizeof(buf), " %.0f\u516c\u91cc/\u65f6", g_car.avg_speed);
    lv_label_set_text(label_avg_speed, buf);'''
new = '''    lv_snprintf(buf, sizeof(buf), "\u901f\u5ea6:%.0f", g_car.speed);
    lv_label_set_text(label_cur_speed, buf);

    lv_snprintf(buf, sizeof(buf), "\u5747\u901f:%.0f", g_car.avg_speed);
    lv_label_set_text(label_avg_speed, buf);

    lv_snprintf(buf, sizeof(buf), " %.1f\u516c\u91cc", g_car.total_distance);
    lv_label_set_text(label_distance, buf);'''
assert t.count(old) == 1, 'anchor6'
t = t.replace(old, new, 1)

open(p, 'wb').write(t.encode('utf-8'))
print('dashboard_driving.c updated, changed:', orig != t)
