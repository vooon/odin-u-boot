/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * struct loader_2nd_header of Sophgo's first-stage loader, 32 bytes, at
 * the start of the image. The loader enters either at the start or
 * right after the header.
 */

#if defined(CONFIG_SOPHGO_FSBL_HEADER) && !defined(CONFIG_XPL_BUILD)
	b	1f			/* jump0 */
	.word	0x33334c42		/* magic "BL33" */
	.word	0			/* cksum, set when fip.bin is packed */
	.word	0			/* size, set when fip.bin is packed */
	.quad	CONFIG_TEXT_BASE	/* runaddr */
	.word	0			/* reserved1 */
	.word	0			/* reserved2 */
1:
#endif
	b	reset
