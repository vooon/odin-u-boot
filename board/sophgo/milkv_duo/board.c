// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2024, Kongyang Liu <seashell11234455@gmail.com>
 */

#include <dm/lists.h>

#include <asm/io.h>
#include <linux/kernel.h>
#include <linux/types.h>

#include "../common/ethernet.h"

#define PINMUX_BASE		0x03001000
#define PINMUX_FUNC_MASK	0x7

/*
 * Pin functions of the Milk-V Duo's header and camera connector, as
 * Sophgo's U-Boot sets them for this board. Sophgo's kernel has no pin
 * controller driver and relies on the boot loader for this.
 */
static const struct {
	u16 offset;
	u8 func;
} milkv_duo_pinmux[] = {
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

static void milkv_duo_pinmux_init(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(milkv_duo_pinmux); i++)
		clrsetbits_le32((void *)(PINMUX_BASE + milkv_duo_pinmux[i].offset),
				PINMUX_FUNC_MASK, milkv_duo_pinmux[i].func);
}

int board_init(void)
{
	if (IS_ENABLED(CONFIG_MILKV_DUO_PINMUX))
		milkv_duo_pinmux_init();

	if (IS_ENABLED(CONFIG_SYSRESET_CV1800B))
		device_bind_driver(gd->dm_root, "cv1800b_sysreset", "sysreset", NULL);

	if (IS_ENABLED(CONFIG_NET_LEGACY))
		cv1800b_ephy_init();

	return 0;
}
