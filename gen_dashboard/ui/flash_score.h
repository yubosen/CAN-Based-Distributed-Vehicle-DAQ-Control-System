/**
 * @file    flash_score.h
 * @brief   驾驶评分历史 Flash 存储（掉电保存）
 *
 * 将 score_history[10] / score_hist_idx 存入 STM32 内部 Flash
 * 最后一个 128KB 扇区（扇区10, 0x080C0000），采用 64 字节槽位
 * 循环写入：最多写 2048 次才需要擦除一次，避免频繁擦写损耗。
 */
#ifndef __FLASH_SCORE_H__
#define __FLASH_SCORE_H__

#include <stdint.h>

/* 上电调用：从 Flash 读取历史；无有效数据时初始化全 100 分 */
void flash_score_init(void);

/* 保存当前 score_history / score_hist_idx 到下一个槽位 */
void flash_score_save(void);

#endif /* __FLASH_SCORE_H__ */
