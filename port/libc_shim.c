/**
 * \file libc_shim.c
 * \brief 最小 libc 支撑(-nostdlib 下 GCC 可能生成的库函数调用)
 *
 * 只提供 memcpy/memset/memcmp/strlen;不做堆分配,避免引入 newlib。
 */
#include <stddef.h>
#include <stdint.h>

/**
 * \brief 内存拷贝(不做重叠处理)
 */
void *memcpy(void *dst, const void *src, size_t len)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;

    while (len-- > 0U)
    {
        *d++ = *s++;
    }
    return dst;
}

/**
 * \brief 内存填充
 */
void *memset(void *dst, int value, size_t len)
{
    uint8_t *d = (uint8_t *)dst;

    while (len-- > 0U)
    {
        *d++ = (uint8_t)value;
    }
    return dst;
}

/**
 * \brief 内存比较
 */
int memcmp(const void *a, const void *b, size_t len)
{
    const uint8_t *pa = (const uint8_t *)a;
    const uint8_t *pb = (const uint8_t *)b;

    while (len-- > 0U)
    {
        if (*pa != *pb)
        {
            return (int)(*pa) - (int)(*pb);
        }
        pa++;
        pb++;
    }
    return 0;
}

/**
 * \brief 字符串长度
 */
size_t strlen(const char *str)
{
    size_t len = 0U;

    while (str[len] != '\0')
    {
        len++;
    }
    return len;
}
