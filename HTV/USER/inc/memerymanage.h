/*******************************************************************
* @Company:	WuHan GOOD Technology CO.,Ltd
            Copyright(c) 2016, 固德科技, All right reserved
* @Author:	DIMjay
* @File Name:	memerymanage.h
* @Module Name:
* @Description:
* @Development Tools:	Keil MDK-ARM V5.11
* @Revision History:
      2016-07-05:		首次发布
                        HW_VER	"V1.0"	SW_VER	"V1.0"

********************************************************************/
#ifndef MEMERYMANAGE_H
#define MEMERYMANAGE_H

#include "global.h"

void mymemset(void *s,u8 c,u32 count);

void mymemcpy(void *des,void *src,u32 n);

void myfree(void *ptr);

void *mymalloc(u32 size);

void *myrealloc(void *ptr,u32 size);

u8 mymemperused(void);

static void mem_init(void);

static u8 mem_perused(void);

static u32 mem_malloc(u32 size);

static u8 mem_free(u32 offset);

#endif // MEMERYMANAGE_H














