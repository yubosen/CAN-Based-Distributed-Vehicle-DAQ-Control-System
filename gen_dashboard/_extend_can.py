# -*- coding: utf-8 -*-
"""can_obd.h/c 扩展 v2：纯代码锚点（GBK 编码）"""
import io

# ============ can_obd.h ============
hp = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\can_obd.h"
with open(hp, "rb") as f:
    hs = f.read().decode("gbk")
hs = hs.replace("\r\n", "\n")

anchor_h = "void obd_parse_frame(uint32_t id, const uint8_t *d, uint8_t dlc);"
assert hs.count(anchor_h) == 1, "can_obd.h 锚点失败"
insert_h = anchor_h + "\n\n/* ============ F103 从机通信 ============ */\n" \
    "#define CAN_SLAVE_DATA_ID    0x1F0   /* F103 -> 探索者: 传感器数据帧 */\n" \
    "#define CAN_MASTER_CTRL_ID   0x1E0   /* 探索者 -> F103: 控制帧 */\n\n" \
    "/* 控制指令码 */\n" \
    "#define CTRL_LED1       0x01\n" \
    "#define CTRL_LED2       0x02\n" \
    "#define CTRL_BUZZER     0x03\n" \
    "#define CTRL_MOTOR_PWM  0x04\n\n" \
    "/* 控制帧发送 (0x1E0): cmd=指令码, param=0/1 或 PWM 0-100 */\n" \
    "void can_send_control_frame(uint8_t cmd, uint8_t param);"
hs = hs.replace(anchor_h, insert_h)
hs = hs.replace("\n", "\r\n")
with io.open(hp, "w", encoding="gbk", newline="") as f:
    f.write(hs)
print("can_obd.h OK")

# ============ can_obd.c ============
cp = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\can_obd.c"
with open(cp, "rb") as f:
    cs = f.read().decode("gbk")
cs = cs.replace("\r\n", "\n")

# 1. include can_test.h
anchor_inc = '#include "car_dashboard.h"\n#include "can_obd.h"'
assert cs.count(anchor_inc) == 1, "include 锚点失败"
cs = cs.replace(anchor_inc, anchor_inc + '\n#include "can_test.h"')

# 2. 0x1F0 分支：在 0x7E8 检查前插入
anchor_if = "    /* ֻ���� ECU ��׼��Ӧ֡ 0x7E8 */\n    if (id != OBD_RESPONSE_ID) return;"
# 如果乱码注释匹配失败，退化为只匹配 if 语句
if cs.count(anchor_if) != 1:
    anchor_if = "    if (id != OBD_RESPONSE_ID) return;"
    assert cs.count(anchor_if) == 1, "if 锚点失败"

insert_if = """    /* ===== F103 从机数据帧 0x1F0 解析 ===== */
    if (id == CAN_SLAVE_DATA_ID)
    {
        if (dlc < 8) return;
        /* 帧格式:
         *   d[0] = 车速 km/h
         *   d[1] = 转速 RPM/10
         *   d[2] = 车内温度 ℃+40
         *   d[3] = 湿度 %RH
         *   d[4] = 大气压 hPa/2
         *   d[5] = 电位器1 0-255
         *   d[6] = 电位器2 0-255
         *   d[7] = 标志位: bit0=急刹, bit1=急加速, bit2=蜂鸣器, bit3=LED1, bit4=LED2
         */
        g_car.speed          = (float)d[0];
        g_car.rpm            = (float)d[1] * 10.0f;
        g_car.temp_inside    = (float)d[2] - 40.0f;
        g_car.humidity       = (float)d[3];
        g_car.pressure       = (float)d[4] * 2.0f;
        g_car.pot1           = (float)d[5] * 100.0f / 255.0f;
        g_car.pot2           = (float)d[6] * 100.0f / 255.0f;
        g_car.ev_harsh_brake = (d[7] & 0x01) ? true : false;
        g_car.ev_harsh_accel = (d[7] & 0x02) ? true : false;
        g_car.buzzer_on      = (d[7] & 0x04) ? true : false;
        g_car.led1_on        = (d[7] & 0x08) ? true : false;
        g_car.led2_on        = (d[7] & 0x10) ? true : false;
        return;
    }

""" + anchor_if

cs = cs.replace(anchor_if, insert_if)

# 3. 文件末尾加控制帧发送
cs = cs.rstrip()
cs += """

/*============================================================
 * 控制帧发送 (0x1E0): 探索者 -> F103 执行器
 *   cmd  = CTRL_LED1/LED2/BUZZER/MOTOR_PWM
 *   param = 0(关)/1(开) 或 PWM 0-100
 *============================================================*/
void can_send_control_frame(uint8_t cmd, uint8_t param)
{
    uint8_t frame[8];

    frame[0] = cmd;
    frame[1] = param;
    frame[2] = frame[3] = frame[4] = 0x00;
    frame[5] = frame[6] = frame[7] = 0x00;

    CAN_Test_Send(CAN_MASTER_CTRL_ID, frame, 8);
}
"""

cs = cs.replace("\n", "\r\n")
with io.open(cp, "w", encoding="gbk", newline="") as f:
    f.write(cs)
print("can_obd.c OK")
