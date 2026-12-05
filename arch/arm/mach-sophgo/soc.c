// SPDX-License-Identifier: GPL-2.0+
/*
 * Sophgo SG2000/SG2002, Cortex-A53 core: memory map and memory size.
 */

#include <cpu_func.h>
#include <fdtdec.h>
#include <init.h>
#include <stdio.h>
#include <asm/system.h>
#include <asm/armv8/mmu.h>

static struct mm_region sophgo_mem_map[] = {
	{
		/* Peripherals, boot ROM, on-chip RAM */
		.virt = 0x00000000UL,
		.phys = 0x00000000UL,
		.size = 0x80000000UL,
		.attrs = PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) |
			 PTE_BLOCK_NON_SHARE |
			 PTE_BLOCK_PXN | PTE_BLOCK_UXN
	}, {
		/* DDR */
		.virt = 0x80000000UL,
		.phys = 0x80000000UL,
		.size = 0x80000000UL,
		.attrs = PTE_BLOCK_MEMTYPE(MT_NORMAL) |
			 PTE_BLOCK_INNER_SHARE
	}, {
		/* List terminator */
		0,
	}
};

struct mm_region *mem_map = sophgo_mem_map;

int dram_init(void)
{
	return fdtdec_setup_mem_size_base();
}

int dram_init_banksize(void)
{
	return fdtdec_setup_memory_banksize();
}

#if IS_ENABLED(CONFIG_DISPLAY_CPUINFO)
int print_cpuinfo(void)
{
	printf("CPU:   Sophgo SG200x, Cortex-A53, EL%d\n", current_el());
	return 0;
}
#endif
