// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2024, Kongyang Liu <seashell11234455@gmail.com>
 */

#include <dm/lists.h>

#include <asm/global_data.h>
#include <asm/io.h>
#include <linux/kernel.h>
#include <linux/types.h>

#include "../common/ethernet.h"

DECLARE_GLOBAL_DATA_PTR;

#define PINMUX_BASE		0x03001000
#define PINMUX_FUNC_MASK	0x7

/*
 * Pin functions of the boards' headers and camera connectors, as
 * Sophgo's U-Boot sets them. Sophgo's kernel has no pin
 * controller driver and relies on the boot loader for this.
 */
struct pinmux_entry {
	u16 offset;
	u8 func;
};

static const struct pinmux_entry milkv_duo_pinmux[] = {
	{ 0x088, 1 },	/* SD1_GPIO0: UART4_RX */
	{ 0x084, 1 },	/* SD1_GPIO1: UART4_TX */
	{ 0x0a8, 3 },	/* ADC1: XGPIOB_3 */
	{ 0x0ac, 3 },	/* USB_VBUS_DET: XGPIOB_6 */
	{ 0x0f8, 4 },	/* PAD_MIPIRX0P: CAM_MCLK0 */
	{ 0x0ec, 3 },	/* PAD_MIPIRX1N: XGPIOC_8 */
	{ 0x01c, 3 },	/* SD0_PWR_EN: XGPIOA_14 */
	{ 0x020, 3 },	/* SPK_EN: XGPIOA_15 */
	{ 0x03c, 3 },	/* SPINOR_MISO: XGPIOA_23 */
	{ 0x040, 3 },	/* SPINOR_CS_X: XGPIOA_24 */
	{ 0x030, 3 },	/* SPINOR_SCK: XGPIOA_22 */
	{ 0x034, 3 },	/* SPINOR_MOSI: XGPIOA_25 */
	{ 0x038, 3 },	/* SPINOR_WP_X: XGPIOA_27 */
	{ 0x02c, 3 },	/* SPINOR_HOLD_X: XGPIOA_26 */
	{ 0x068, 3 },	/* PWR_SEQ2: PWR_GPIO_4 */
	{ 0x04c, 4 },	/* IIC0_SCL: IIC0_SCL */
	{ 0x050, 4 },	/* IIC0_SDA: IIC0_SDA */
	{ 0x0f0, 4 },	/* PAD_MIPIRX1P: IIC1_SDA */
	{ 0x0f4, 4 },	/* PAD_MIPIRX0N: IIC1_SCL */
	{ 0x090, 7 },	/* SD1_D2: PWM_5 */
	{ 0x094, 7 },	/* SD1_D1: PWM_6 */
	{ 0x0a0, 1 },	/* SD1_CLK: SPI2_SCK */
	{ 0x09c, 1 },	/* SD1_CMD: SPI2_SDO */
	{ 0x098, 1 },	/* SD1_D0: SPI2_SDI */
	{ 0x08c, 1 },	/* SD1_D3: SPI2_CS_X */
};

/* The same for the Milk-V Duo 256M (SG2002). */
static const struct pinmux_entry milkv_duo_256m_pinmux[] = {
	{ 0x1ac, 4 },	/* PAD_MIPI_TXM1: IIC2_SDA (camera) */
	{ 0x1b0, 4 },	/* PAD_MIPI_TXP1: IIC2_SCL (camera) */
	{ 0x1b8, 4 },	/* PAD_MIPI_TXP0: CAM_MCLK0 */
	{ 0x1a8, 3 },	/* PAD_MIPI_TXP2: XGPIOC_17 (camera reset) */
	{ 0x070, 1 },	/* IIC0_SCL: UART1_TX */
	{ 0x074, 1 },	/* IIC0_SDA: UART1_RX */
	{ 0x064, 3 },	/* JTAG_CPU_TMS: XGPIOA_19 */
	{ 0x068, 2 },	/* JTAG_CPU_TCK: PWM_6 */
	{ 0x0d4, 2 },	/* SD1_D2: UART2_TX (console) */
	{ 0x0d8, 2 },	/* SD1_D1: UART2_RX (console) */
	{ 0x0e4, 1 },	/* SD1_CLK: SPI2_SCK */
	{ 0x0e0, 1 },	/* SD1_CMD: SPI2_SDO */
	{ 0x0dc, 1 },	/* SD1_D0: SPI2_SDI */
	{ 0x0d0, 1 },	/* SD1_D3: SPI2_CS_X */
	{ 0x038, 3 },	/* SD0_PWR_EN: XGPIOA_14 */
	{ 0x03c, 3 },	/* SPK_EN: XGPIOA_15 */
	{ 0x05c, 3 },	/* EMMC_CMD: XGPIOA_23 */
	{ 0x060, 3 },	/* EMMC_DAT1: XGPIOA_24 */
	{ 0x050, 3 },	/* EMMC_CLK: XGPIOA_22 */
	{ 0x054, 3 },	/* EMMC_DAT0: XGPIOA_25 */
	{ 0x058, 3 },	/* EMMC_DAT3: XGPIOA_27 */
	{ 0x04c, 3 },	/* EMMC_DAT2: XGPIOA_26 */
	{ 0x088, 3 },	/* PWR_SEQ2: PWR_GPIO_4 */
	{ 0x0ac, 0 },	/* PWR_GPIO2: PWR_GPIO_2 (LED) */
	{ 0x0f8, 3 },	/* ADC1: XGPIOB_3 */
	{ 0x108, 3 },	/* USB_VBUS_DET: XGPIOB_6 */
};

static void pinmux_init(const struct pinmux_entry *table, int count)
{
	int i;

	for (i = 0; i < count; i++)
		clrsetbits_le32((void *)(uintptr_t)(PINMUX_BASE + table[i].offset),
				PINMUX_FUNC_MASK, table[i].func);
}

#if IS_ENABLED(CONFIG_BOARD_EARLY_INIT_F)
/* Before the console starts: on the Duo 256M it is on header pins. */
int board_early_init_f(void)
{
	if (IS_ENABLED(CONFIG_MILKV_DUO_256M_PINMUX))
		pinmux_init(milkv_duo_256m_pinmux,
			    ARRAY_SIZE(milkv_duo_256m_pinmux));

	return 0;
}
#endif

int board_init(void)
{
	if (IS_ENABLED(CONFIG_MILKV_DUO_PINMUX))
		pinmux_init(milkv_duo_pinmux, ARRAY_SIZE(milkv_duo_pinmux));
	if (IS_ENABLED(CONFIG_MILKV_DUO_256M_PINMUX) &&
	    !IS_ENABLED(CONFIG_BOARD_EARLY_INIT_F))
		pinmux_init(milkv_duo_256m_pinmux,
			    ARRAY_SIZE(milkv_duo_256m_pinmux));

	if (IS_ENABLED(CONFIG_SYSRESET_CV1800B))
		device_bind_driver(gd->dm_root, "cv1800b_sysreset", "sysreset", NULL);

	if (IS_ENABLED(CONFIG_NET_LEGACY))
		cv1800b_ephy_init();

	return 0;
}
