/**
 * @file    flash_score.c
 * @brief   驾驶评分历史 Flash 存储（掉电保存）
 *
 * 存储方案：
 *  - 使用 STM32F407 内部 Flash 扇区10（0x080C0000，128KB，最后第二扇区）。
 *    用户代码通常 < 700KB，不会与该扇区冲突。
 *  - 扇区按 64 字节划分为 2048 个槽位，每个槽位 48 字节有效数据：
 *      magic(4B) + score_history[10](40B) + score_hist_idx(4B)
 *  - 每次保存写入下一个槽位（无需擦除，µs 级完成）；
 *    槽位写满后才擦除整个扇区重新开始（128KB 擦除约 1~2s，仅首次或
 *    写满 2048 次时发生，正常使用可忽略）。
 *  - 上电读取时从最后一个槽位向前扫描 magic，找到最新一次保存的数据。
 */
#include "stm32f4xx_hal.h"
#include "flash_score.h"
#include <string.h>

/* 评分历史数组（定义在 hw_stub.c，这里只声明引用） */
extern int score_history[10];
extern int score_hist_idx;

/*============================================================
 * Flash 区域定义
 *============================================================*/
#define FLASH_SCORE_SECTOR    FLASH_SECTOR_10          /* 扇区10 */
#define FLASH_SCORE_BASE      0x080C0000u              /* 扇区10 起始地址 */
#define FLASH_SCORE_MAGIC     0xA55A5A5Au              /* 有效性魔数 */

#define SLOT_STRIDE           64u                      /* 槽位步长(字节) */
#define SLOT_DATA_SIZE        48u                      /* 有效数据 48B */
#define SLOT_COUNT            (128u*1024u/SLOT_STRIDE) /* 2048 个槽位 */

/* 槽位数据结构（48 字节，4 字节对齐，无需 packed） */
typedef struct {
    uint32_t magic;               /* 有效性魔数 */
    int32_t  score[10];           /* 评分历史 10 条 */
    int32_t  idx;                 /* 历史索引 */
} score_slot_t;

/* 下一个待写入槽位号（0 ~ SLOT_COUNT-1），运行时维护 */
static uint32_t s_next_slot = 0;

/*============================================================
 * 内部函数
 *============================================================*/

/* 从后往前查找最新有效槽位，找不到返回 -1 */
static int32_t find_latest_slot(void)
{
    const score_slot_t *p;

    for (int32_t i = (int32_t)SLOT_COUNT - 1; i >= 0; i--)
    {
        p = (const score_slot_t *)(FLASH_SCORE_BASE + (uint32_t)i * SLOT_STRIDE);
        if (p->magic == FLASH_SCORE_MAGIC)
            return i;
    }
    return -1;
}

/* 擦除整个存储扇区（槽位写满或首次写入前） */
static void erase_score_sector(void)
{
    FLASH_EraseInitTypeDef er = {0};
    uint32_t err = 0;

    er.TypeErase   = FLASH_TYPEERASE_SECTORS;
    er.Sector      = FLASH_SCORE_SECTOR;
    er.NbSectors   = 1;
    er.VoltageRange = FLASH_VOLTAGE_RANGE_3;

    HAL_FLASH_Unlock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR |
                           FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR |
                           FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    HAL_FLASHEx_Erase(&er, &err);
    HAL_FLASH_Lock();
}

/*============================================================
 * 对外接口
 *============================================================*/

/* 上电读取历史；无有效数据则初始化为全 100 分 */
void flash_score_init(void)
{
    int32_t s = find_latest_slot();

    if (s >= 0)
    {
        const score_slot_t *p =
            (const score_slot_t *)(FLASH_SCORE_BASE + (uint32_t)s * SLOT_STRIDE);

        memcpy(score_history, p->score, sizeof(score_history));
        score_hist_idx = (int)p->idx;
        s_next_slot = (uint32_t)(s + 1) % SLOT_COUNT;   /* 下一个可写槽位 */
    }
    else
    {
        /* 首次上电 / 数据无效：填默认 100 分 */
        for (int i = 0; i < 10; i++)
            score_history[i] = 100;
        score_hist_idx = 0;
        s_next_slot = 0;
    }
}

/* 保存当前评分历史到下一个槽位 */
void flash_score_save(void)
{
    score_slot_t slot;
    uint32_t addr;
    uint32_t *src;
    uint32_t w;

    /* 槽位已循环回 0：先擦除扇区（全新芯片首字节 0xFF 则无需擦） */
    if (s_next_slot == 0)
    {
        uint32_t head = *(volatile uint32_t *)FLASH_SCORE_BASE;
        if (head != 0xFFFFFFFFu)
            erase_score_sector();
    }

    /* 组装 48 字节有效数据 */
    memset(&slot, 0xFF, sizeof(slot));
    slot.magic = FLASH_SCORE_MAGIC;
    memcpy(slot.score, score_history, sizeof(score_history));
    slot.idx   = (int32_t)score_hist_idx;

    /* 按 32 位字逐个写入目标槽位 */
    HAL_FLASH_Unlock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR |
                           FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR |
                           FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);

    addr = FLASH_SCORE_BASE + s_next_slot * SLOT_STRIDE;
    src  = (uint32_t *)&slot;
    for (w = 0; w < SLOT_DATA_SIZE / 4u; w++)
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr + w * 4u, src[w]);

    HAL_FLASH_Lock();

    s_next_slot = (s_next_slot + 1) % SLOT_COUNT;
}
