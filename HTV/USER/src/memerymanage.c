#include "memerymanage.h"

///
/// \brief memmapbase
/// 内存池(4字节对齐)
///
__align(4) u8 membase[MEM_MAX_SIZE];

///
/// \brief memmapbase
/// 内存管理表
///
u16 memmapbase[MEM_ALLOC_TABLE_SIZE];

///
/// \brief memtblsize
/// 内存表大小
///
const u32 memtblsize = MEM_ALLOC_TABLE_SIZE;

///
/// \brief memblksize
/// 内存分块大小
///
const u32 memblksize = MEM_BLOCK_SIZE;

///
/// \brief memsize
/// 内存总大小
///
const u32 memsize = MEM_MAX_SIZE;

///
/// \brief mallco_dev
/// 内存管理控制器
///
struct _m_mallco_dev mallco_dev=
{
    // 内存初始化
    mem_init,

    // 内存使用率
    mem_perused,

    // 内存池
    membase,

    // 内存管理状态表
    memmapbase,

    // 内存管理未就绪
    0,
};

///
/// \brief mymemcpy
/// 复制内存
///
/// \param des
/// 目的地址
///
/// \param src
/// 源地址
///
/// \param n
/// 需要复制的内存长度(字节为单位)
///
void mymemcpy(void *des,void *src,u32 n)
{
    u8 *xdes = des;
    u8 *xsrc = src;
    while(n--)
    {
			u8 a= *xdes;
        *xdes++ = *xsrc++;
    }
}

///
/// \brief mymemset
/// 设置内存
///
/// \param s
/// 内存首地址
///
/// \param c
/// 要设置的值
///
/// \param count
/// 需要设置的内存大小(字节为单位)
///
void mymemset(void *s,u8 c,u32 count)
{
    u8 *xs = s;
    while(count--)
    {
        *xs++ = c;
    }
}

///
/// \brief myfree
/// 释放内存
///
/// \param ptr
/// 内存首地址
///
void myfree(void *ptr)
{
    u32 offset;
    if(ptr == NULL)
    {
        return;
    }
    offset = (u32)ptr - (u32)mallco_dev.membase;
    mem_free(offset);
}

///
/// \brief mymalloc
/// 分配内存
///
/// \param size
/// 内存大小(字节)
///
/// \return
/// 分配到的内存首地址
///
void *mymalloc(u32 size)
{
    u32 offset;
    offset = mem_malloc(size);
    if(offset == 0XFFFFFFFF)
    {
        return NULL;
    }
    else
    {
        return (void*)((u32)mallco_dev.membase+offset);
    }
}

///
/// \brief myrealloc
/// 重新分配内存
///
/// \param ptr
/// 旧内存首地址
///
/// \param size
/// 要分配的内存大小(字节)
///
/// \return
/// 新分配到的内存首地址
///
void *myrealloc(void *ptr,u32 size)
{
    u32 offset;
    offset = mem_malloc(size);
    if(offset == 0XFFFFFFFF)
    {
        return NULL;
    }
    else
    {
        mymemcpy((void*)((u32)mallco_dev.membase + offset),ptr,size);
        myfree(ptr);
        return (void*)((u32)mallco_dev.membase + offset);
    }
}

///
/// \brief mymemperused
/// 获取内存使用率
///
/// \return
/// 使用率(0~100)
///
u8 mymemperused(void)
{
    return mem_perused();
}

///
/// \brief mem_init
/// 内存管理初始化
///
static void mem_init(void)
{
    mymemset(mallco_dev.memmap, 0,memtblsize*2);
    mymemset(mallco_dev.membase, 0,memsize);
    mallco_dev.memrdy = 1;
}

///
/// \brief mem_perused
/// 获取内存使用率
///
/// \return
/// 使用率(0~100)
///
static u8 mem_perused(void)
{
    u32 used = 0;
    u32 i;
    for(i = 0;i < memtblsize;i ++)
    {
        if(mallco_dev.memmap[i])
        {
            used++;
        }
    }
    return (used*100) / (memtblsize);
}

///
/// \brief mem_malloc
/// 内存分配
///
/// \param size
/// 要分配的内存大小(字节)
///
/// \return
/// 分配成功返回内存地址偏移，否则返回0XFFFFFFFF
///
static u32 mem_malloc(u32 size)
{
    signed long offset = 0;
    u16 nmemb;
    u16 cmemb = 0;
    u32 i;
    if(!mallco_dev.memrdy)
    {
        mallco_dev.init();
    }
    if(size == 0)
    {
        return 0XFFFFFFFF;
    }
    nmemb = size / memblksize;
    if(size % memblksize)
    {
        nmemb++;
    }
    for(offset = memtblsize - 1;offset >= 0;offset--)
    {
        if(!mallco_dev.memmap[offset])
        {
            cmemb++;
        }
        else
        {
            cmemb=0;
        }
        if(cmemb == nmemb)
        {
            for(i = 0;i < nmemb;i++)
            {
                mallco_dev.memmap[offset + i] = nmemb;
            }
            return (offset * memblksize);
        }
    }
    return 0XFFFFFFFF;
}

///
/// \brief mem_free
/// 释放内存
///
/// \param offset
/// 内存地址偏移
///
/// \return
/// 释放成功返回0;否则返回1
///
static u8 mem_free(u32 offset)
{
    int i;
    if(!mallco_dev.memrdy)
    {
        mallco_dev.init();
        return 1;
    }
    if(offset < memsize)
    {
        int index = offset / memblksize;
        int nmemb = mallco_dev.memmap[index];
        for(i = 0;i < nmemb;i++)
        {
            mallco_dev.memmap[index + i] = 0;
        }
        return 0;
    }
    else
    {
        return 2;
    }
}














