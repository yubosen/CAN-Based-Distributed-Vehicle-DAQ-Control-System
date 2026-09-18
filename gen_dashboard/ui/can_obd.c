/**
 * @file    can_obd.c
 * @brief   OBD-II ��Ӧ֡����ʵ��
 *
 * ��׼ OBD-II (ISO 15765-4) ��Ӧ֡��ʽ:
 *   ID      = 0x7E8  (ECU ��׼��Ӧ)
 *   data[0] = 0x41   (ģʽ 01 ����)
 *   data[1] = PID    (���� ID)
 *   data[2..7] = ��������
 *
 * ������ʽ����Ŀ�ĵ�������2: OBD-II PID��������:
 *   0x0C ת��      = (A*256+B)/4            RPM
 *   0x0D ����      = A                      km/h
 *   0x05 ˮ��      = A-40                   ��
 *   0x42 ��ѹ      = A/4                    V
 *   0x11 ������    = A*100/255              %
 *   0x04 ����      = A*100/255              %
 *   0x5C �����¶�  = A-40                   ��
 */

#include "car_dashboard.h"
#include "can_obd.h"
#include "can_test.h"
#include "stm32f4xx_hal.h"

/* ��ѯ PID �б���ת��/����/ˮ��/��ѹ/������/���� */
const uint8_t obd_pid_list[OBD_PID_COUNT] = {
    PID_ENGINE_RPM, PID_VEHICLE_SPEED, PID_COOLANT_TEMP,
    PID_BATTERY_VOLT, PID_THROTTLE_POS, PID_ENGINE_LOAD
};

/* 0x1F0 D7 ��־λ���μ�⣨0->1 ��Ե��Ų���һ���¼��� */
static uint8_t  s_prev_flags    = 0;
/* ��� 0x7E8 Ӧ��֡��ʱ�䣨OBD �������ȼ��� ��ĵ 6.1�� */
static uint32_t s_obd_last_tick = 0;

void obd_parse_frame(uint32_t id, const uint8_t *d, uint8_t dlc)
{
    uint8_t pid;

    /* ֻ���� ECU ��׼��Ӧ֡ 0x7E8 */
    /* ===== F103 �ӻ�����֡ 0x1F0 ���� ===== */
    if (id == CAN_SLAVE_DATA_ID)
    {
        if (dlc < 8) return;
        /* ֡��ʽ:
         *   d[0] = ���� km/h
         *   d[1] = ת�� RPM/10
         *   d[2] = �����¶� ��+40
         *   d[3] = ʪ�� %RH
         *   d[4] = ����ѹ hPa/2
         *   d[5] = ��λ��1 0-255
         *   d[6] = ��λ��2 0-255
         *   d[7] = ��־λ: bit0=��ɲ, bit1=������, bit2=������, bit3=LED1, bit4=LED2
         */
        /* Doc 6.1: OBD ���ݣ�0x7E8���� rpm/speed ���ȼ��� 1s ��δ�յ� OBD ����ʹ�ôӻ����ݣ� */
        if (HAL_GetTick() - s_obd_last_tick > 1000)
        {
            g_car.speed          = (float)d[0];
            g_car.rpm            = (float)d[1] * 10.0f;
        }
        g_car.temp_inside    = (float)d[2] - 40.0f;
        g_car.humidity       = (float)d[3];
        g_car.pressure       = (float)d[4] * 2.0f;
        g_car.pot1           = (float)d[5] * 100.0f / 255.0f;
        g_car.pot2           = (float)d[6] * 100.0f / 255.0f;

        /* ��Ե��⣺D7 ��־λ�� 0->1 ͻ��Ų���һ���¼����ⳤʱ���ñ�־���¶��μ���/�������� */
        {
            uint8_t flags = d[7];
            if ((flags & 0x01) && !(s_prev_flags & 0x01)) g_car.ev_harsh_brake = true;
            if ((flags & 0x02) && !(s_prev_flags & 0x02)) g_car.ev_harsh_accel = true;
            s_prev_flags = flags;
            g_car.buzzer_on = (flags & 0x04) ? true : false;
            g_car.led1_on   = (flags & 0x08) ? true : false;
            g_car.led2_on   = (flags & 0x10) ? true : false;
        }
        return;
    }

    if (id != OBD_RESPONSE_ID) return;
    /* ������Ҫ: ģʽ + PID + 1 �ֽ����� */
    if (dlc < 4) return;

    s_obd_last_tick = HAL_GetTick();   /* ��¼ OBD ��Ӧʱ��䣨���ȼ��ж��ã� */

    pid = d[2];   /* ��׼��ʽ: d[0]=�ֽ��� d[1]=41 d[2]=PID */

    switch (pid)
    {
    case PID_ENGINE_RPM:      /* 0x0C ������ת��: (A*256+B)/4 */
        g_car.rpm = (float)(((uint16_t)d[3] << 8) | d[4]) / 4.0f;
        break;

    case PID_VEHICLE_SPEED:   /* 0x0D ����: A */
        g_car.speed = (float)d[3];
        break;

    case PID_COOLANT_TEMP:    /* 0x05 ��ȴҺ�¶�: A-40 */
        g_car.temp = (float)d[3] - 40.0f;
        break;

    case PID_BATTERY_VOLT:    /* 0x42 ��ص�ѹ: A/4 */
        g_car.voltage = (float)d[3] / 4.0f;
        break;

    case PID_THROTTLE_POS:    /* 0x11 �����ſ���: A*100/255 */
        g_car.throttle = (float)d[3] * 100.0f / 255.0f;
        break;

    case PID_ENGINE_LOAD:     /* 0x04 ����������: A*100/255 */
        g_car.engine_load = (float)d[3] * 100.0f / 255.0f;
        break;

    case PID_OIL_TEMP:        /* 0x5C �����¶�: A-40 */
        g_car.oil_temp = (float)d[3] - 40.0f;
        break;

    default:
        /* δ֧�ֵ� PID ���� */
        break;
    }
}

/*============================================================
 * ����֡���� (0x1E0): ̽���� -> F103 ִ����
 *   cmd  = CTRL_LED1/LED2/BUZZER/MOTOR_PWM
 *   param = 0(��)/1(��) �� PWM 0-100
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

/*============================================================
 * ������֡���� (doc 4.2 / 5.3 / 6.4):
 *   0x1D0 ����AI���� -> ̽����: ���ѡ�ָ�ʶ���ı��ϱ�
 *   0x1D1 ̽���� -> ����AI����: ����/ֹͣ����ָ��
 *============================================================*/
static const char *voice_cmd_text(uint8_t cmd_id)
{
    switch (cmd_id)
    {
    case 1:  return "\262\351\314\354\306\370";
    case 2:  return "\262\245\267\305\322\364\300\326";
    case 3:  return "\262\351\321\257\263\265\301\276\327\264\314\254";
    case 4:  return "\264\362\277\252\277\325\265\367";
    case 5:  return "\271\330\261\325\277\325\265\367";
    case 6:  return "\265\274\272\275\273\330\274\322";
    default: return "\316\264\326\252\326\270\301\356";
    }
}

/* ������: ���� 0x1D0 (��������/�¼�)��д��С�ǶԻ����� */
void can_handle_voice_frame(uint32_t id, const uint8_t *d, uint8_t dlc)
{
    char buf[32];
    uint8_t i;

    if (dlc < 1) return;

    if (id == CAN_VOICE_UP_ID)
    {
        switch (d[0])
        {
        case VOICE_EVT_WAKEUP:
            xiaozhi_append("\320\241\326\307", "\316\322\324\332\243\254\307\353\275\262");
            break;

        case VOICE_EVT_CMD:
            snprintf(buf, sizeof(buf), "%s", voice_cmd_text(d[1]));
            xiaozhi_append("\320\241\326\307", buf);
            break;

        case VOICE_EVT_TEXT:
            memset(buf, 0, sizeof(buf));
            for (i = 0; i < 6 && i < dlc - 1 && i < (uint8_t)(sizeof(buf) - 1); i++)
                buf[i] = d[i + 1];
            xiaozhi_append("\320\241\326\307", buf);
            break;

        default:
            break;
        }
    }
}

/* ����: ���·��ı� 0x1D1 (TTS ����)��֧�ֳ��ı��֡���� (ÿ֡6�ֽ�) */
void can_send_voice_tts(const char *text)
{
    uint8_t frame[8];
    uint16_t len, offset, chunk;

    if (text == 0) return;
    len = (uint16_t)strlen(text);
    if (len == 0) return;

    offset = 0;
    do {
        chunk = (len - offset > 6) ? 6 : (len - offset);
        frame[0] = VOICE_CMD_TTS;
        frame[1] = (uint8_t)(len - offset);   /* ʣ���ֽ��� */
        {
            uint8_t i;
            for (i = 0; i < 6; i++)
                frame[2 + i] = (offset + i < len) ? (uint8_t)text[offset + i] : 0x00;
        }
        CAN_Test_Send(CAN_VOICE_DOWN_ID, frame, 8);
        offset += chunk;
    } while (offset < len);
}

/* ���������� 0x1D1: ֹͣ���� */
void can_send_voice_stop(void)
{
    uint8_t frame[8] = {VOICE_CMD_STOP, 0, 0, 0, 0, 0, 0, 0};
    CAN_Test_Send(CAN_VOICE_DOWN_ID, frame, 8);
}
