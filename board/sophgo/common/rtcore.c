// SPDX-License-Identifier: GPL-2.0+
/*
 * Start of the real-time core of the CV181x and SG200x, the small C906
 * (C906L), from a FIT image.
 *
 * The first-stage loader sets the core's start address, in a register this
 * stage cannot reach, and leaves the core in reset. Here the image is
 * checked and copied to that address, the mailbox is cleared and the reset
 * is released.
 */

#include <command.h>
#include <cpu_func.h>
#include <image.h>
#include <mapmem.h>
#include <vsprintf.h>
#include <asm/cache.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/kernel.h>

#define C906L_RESET_REG		0x03003024UL
#define C906L_RESET_N		BIT(6)

/*
 * Eight message slots of eight bytes shared by the two cores. They keep
 * their content over a reset and hold anything after a power-on, and
 * Sophgo's firmware reads a configuration block from them when it starts.
 */
#define MAILBOX_SLOTS		0x01900400UL
#define MAILBOX_SLOTS_SIZE	0x40

static void rtcore_hold(void)
{
	writel(readl(C906L_RESET_REG) & ~C906L_RESET_N, C906L_RESET_REG);
}

static void rtcore_release(void)
{
	writel(readl(C906L_RESET_REG) | C906L_RESET_N, C906L_RESET_REG);
}

static int do_rtcore_start(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	const ulong base = CONFIG_RTCORE_MEM_BASE;
	const ulong max = CONFIG_RTCORE_MEM_SIZE;
	const char *uname = "c906l";
	const void *fit, *data;
	ulong addr, load, load_end;
	size_t size;
	uint8_t comp;
	int node, ret;
	void *dst;

	if (argc < 2)
		return CMD_RET_USAGE;
	addr = hextoul(argv[1], NULL);
	if (argc > 2)
		uname = argv[2];

	fit = map_sysmem(addr, 0);
	if (fit_check_format(fit, IMAGE_SIZE_INVAL)) {
		printf("rtcore: no FIT image at 0x%lx\n", addr);
		return CMD_RET_FAILURE;
	}
	node = fit_image_get_node(fit, uname);
	if (node < 0) {
		printf("rtcore: no image '%s' in the FIT\n", uname);
		return CMD_RET_FAILURE;
	}
	if (!fit_image_check_type(fit, node, IH_TYPE_FIRMWARE) ||
	    !fit_image_check_arch(fit, node, IH_ARCH_RISCV)) {
		printf("rtcore: '%s' is not a RISC-V firmware image\n", uname);
		return CMD_RET_FAILURE;
	}
	if (!fit_image_verify(fit, node)) {
		printf("rtcore: '%s' failed its hash check\n", uname);
		return CMD_RET_FAILURE;
	}
	if (fit_image_get_data(fit, node, &data, &size) ||
	    fit_image_get_load(fit, node, &load) ||
	    fit_image_get_comp(fit, node, &comp)) {
		printf("rtcore: '%s' lacks data, load address or compression\n",
		       uname);
		return CMD_RET_FAILURE;
	}
	if (load != base) {
		printf("rtcore: '%s' loads at 0x%lx, the core starts at 0x%lx\n",
		       uname, load, base);
		return CMD_RET_FAILURE;
	}

	rtcore_hold();

	dst = map_sysmem(load, max);
	ret = image_decomp(comp, load, (ulong)data, IH_TYPE_FIRMWARE, dst,
			   (void *)data, size, max, &load_end);
	if (ret) {
		printf("rtcore: '%s' does not fit or does not unpack (%d)\n",
		       uname, ret);
		return CMD_RET_FAILURE;
	}
	flush_cache(load, ALIGN(load_end - load, ARCH_DMA_MINALIGN));
	unmap_sysmem(dst);

	for (ulong i = 0; i < MAILBOX_SLOTS_SIZE; i += 4)
		writel(0, MAILBOX_SLOTS + i);

	rtcore_release();
	printf("Real-time core started: '%s', %lu bytes at 0x%lx\n", uname,
	       load_end - load, load);

	return CMD_RET_SUCCESS;
}

static int do_rtcore_stop(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	rtcore_hold();

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD_WITH_SUBCMDS(rtcore, "real-time core (small C906) of the CV181x and SG200x",
	"start <addr> [<image>] - check the image of the FIT at <addr> (default\n"
	"      'c906l'), copy it to its load address and start the core on it\n"
	"rtcore stop - hold the core in reset\n",
	U_BOOT_SUBCMD_MKENT(start, 3, 0, do_rtcore_start),
	U_BOOT_SUBCMD_MKENT(stop, 1, 0, do_rtcore_stop));
