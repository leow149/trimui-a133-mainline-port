#pragma once
/* What the U-Boot DRAM code needs, for the AR100. All registers are 32 bits wide. */
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <linux/bitops.h>
#include <config.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef unsigned long ulong;
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define DIV_ROUND_UP(n, d) (((n) + (d) - 1) / (d))
#define max(a, b) ({ __typeof__(a) _a = (a); __typeof__(b) _b = (b); _a > _b ? _a : _b; })
#define check_member(s, m, o) _Static_assert(offsetof(struct s, m) == (o), #m)
#define readl(a) (*(volatile u32 *)(a))
#define writel(v, a) (*(volatile u32 *)(a) = (v))
#define readl_relaxed readl
#define writel_relaxed writel
#define setbits_le32(a, s) writel(readl(a) | (s), a)
#define clrbits_le32(a, c) writel(readl(a) & ~(c), a)
#define clrsetbits_le32(a, c, s) writel((readl(a) & ~(c)) | (s), a)
#define dsb() __asm__ volatile("" ::: "memory")
#define dmb() dsb()
#define CFG_SYS_SDRAM_BASE 0x40000000
#define panic(...) __builtin_trap()
#define memcpy __builtin_memcpy
#define debug(...) do { } while (0)
void udelay(unsigned long us);
void mctl_await_completion(u32 *reg, u32 mask, u32 val);
