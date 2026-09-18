/**
 * @file    can_obd.h
 * @brief   OBD-II ��Ӧ֡����ģ��
 *
 * �������� CAN1 �� OBD-II ��׼��Ӧ֡ (ID=0x7E8, ģʽ���� 0x41),
 * �� PID ������������ת��/����/ˮ��/��ѹ�Ȳ���, ����ȫ�� g_car,
 * ���Ǳ��� (dashboard) ��ʾ��
 */
#ifndef __CAN_OBD_H__
#define __CAN_OBD_H__

#include <stdint.h>

/**
 * @brief  ����һ֡ OBD-II ��Ӧ, ���� g_car
 * @param  id   ֡ ID (ӦΪ 0x7E8)
 * @param  d    8 �ֽ�����: d[0]=0x41 ģʽ����, d[1]=PID, d[2..7]=����
 * @param  dlc  ���ݳ���
 */
void obd_parse_frame(uint32_t id, const uint8_t *d, uint8_t dlc);

/* ============ F103 �ӻ�ͨ�� ============ */
#define CAN_SLAVE_DATA_ID    0x1F0   /* F103 -> ̽����: ����������֡ */
#define CAN_MASTER_CTRL_ID   0x1E0   /* ̽���� -> F103: ����֡ */

/* ============ ����AI��Ԫͨ�� (doc 4.2: ������) ============ */
#define CAN_VOICE_UP_ID      0x1D0   /* ����AI���� -> ̽����: ��������/�¼��ϱ� */
#define CAN_VOICE_DOWN_ID    0x1D1   /* ̽���� -> ����AI����: ����ָ��/���� */

/* �������¼����� (0x1D0 D0) */
#define VOICE_EVT_WAKEUP     0x01    /* ���Ѵ� */
#define VOICE_EVT_CMD        0x02    /* ������ָ�� (D1=ָ����) */
#define VOICE_EVT_TEXT       0x03    /* ʶ����ı� (D2..D7=UTF-8, ��6�ֽ�/֡) */

/* ��������ָ����� (0x1D1 D0) */
#define VOICE_CMD_TTS        0x01    /* ���� (D1=����, D2..D7=UTF-8�ı�, ��֡���ͳ����ı�) */
#define VOICE_CMD_STOP       0x02    /* ֹͣ���� */

/* ��������/����֡���� */
void can_handle_voice_frame(uint32_t id, const uint8_t *d, uint8_t dlc);
void can_send_voice_tts(const char *text);
void can_send_voice_stop(void);

/* ����ָ���� */
#define CTRL_LED1       0x01
#define CTRL_LED2       0x02
#define CTRL_BUZZER     0x03
#define CTRL_MOTOR_PWM  0x04

/* ����֡���� (0x1E0): cmd=ָ����, param=0/1 �� PWM 0-100 */
void can_send_control_frame(uint8_t cmd, uint8_t param);
/* ��ѯ�� OBD PID �б����� task_can ÿ 200ms ��һ�� 0x7DF ���� */
#define OBD_PID_COUNT 6
extern const uint8_t obd_pid_list[OBD_PID_COUNT];

#endif /* __CAN_OBD_H__ */
