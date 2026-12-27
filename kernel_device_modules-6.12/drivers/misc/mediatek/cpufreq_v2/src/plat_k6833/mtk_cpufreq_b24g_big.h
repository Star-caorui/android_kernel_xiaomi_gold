/* SPDX-License-Identifier: GPL-2.0 */
/*
 * The OPPs of the big cluster (MT_CPU_DVFS_L) at CPU_LEVEL_2 (B24G)
 *
 * The one place that says which 16 OPPs these are. The cpufreq table, the table
 * the MCUPM firmware reads and the unified power tables are generated from it,
 * so their rows can not come apart.
 */

#ifndef __MTK_CPUFREQ_B24G_BIG_H__
#define __MTK_CPUFREQ_B24G_BIG_H__

/*
 * ROW(khz, volt, pos_div, cap, dyn_pwr, lkg_pwr, cci_col, boost), highest
 * frequency first
 *
 * khz:		a plain number, the enum below is named after it
 * volt:	sign-off voltage in 10 uV. The EEM driver hands it to the firmware as
 *		the OPP's original voltage
 * pos_div:	post divider of the PLL (the clock divider is always 1)
 * cap:		capacity of a core, 1024 at the most
 * dyn_pwr:	dynamic power of a core at volt in uW, proportional to khz * volt^2
 * lkg_pwr:	leakage of a core at volt in uW
 * cci_col:	the column of CCI_B24GTbl (0..15) that has the OPP's CCI OPPs
 * boost:	1 if the OPP is only used while cpufreq's boost is on, 0 if always. The
 *		highest OPP with a 0 is what a capacity of 1024 stands for, so the
 *		ones above it have a cap of 1024 as well
 */
#define MT6833_B24G_BIG_OPPS(ROW)				\
	ROW(2600000, 105000, 1, 1024, 755907, 272017,  0, 1)	\
	ROW(2400000, 105000, 1, 1024, 697760, 272017,  0, 0)	\
	ROW(2306000, 103125, 1, 1011, 646701, 260465,  1, 0)	\
	ROW(2203000, 101250, 1,  995, 597446, 248913,  2, 0)	\
	ROW(2118000,  99375, 1,  978, 556944, 237797,  3, 0)	\
	ROW(1993000,  96875, 1,  952, 505112, 224138,  4, 0)	\
	ROW(1837000,  93750, 1,  931, 443644, 207838,  5, 0)	\
	ROW(1650000,  90000, 2,  893, 374804, 189670,  6, 0)	\
	ROW(1534000,  86875, 2,  864, 327217, 176240,  7, 0)	\
	ROW(1418000,  83750, 2,  836, 282870, 163420,  8, 0)	\
	ROW(1274000,  80000, 2,  797, 233693, 149134,  9, 0)	\
	ROW(1129000,  75625, 2,  753, 186497, 134355, 10, 0)	\
	ROW( 985000,  71875, 2,  732, 147605, 122886, 12, 0)	\
	ROW( 898000,  69375, 2,  697, 125369, 115611, 13, 0)	\
	ROW( 840000,  68125, 4,  667, 113084, 112290, 14, 0)	\
	ROW( 725000,  65000, 4,  611,  88853, 103988, 15, 0)

/* B24G_BIG_<khz>: the index of an OPP, 0 is the highest */
#define B24G_BIG_IDX(khz, ...)	B24G_BIG_##khz,
enum b24g_big_opp {
	MT6833_B24G_BIG_OPPS(B24G_BIG_IDX)
	NR_B24G_BIG_OPP,
};

/* the firmware's table, the EEM driver and the power tables all have 16 rows */
_Static_assert(NR_B24G_BIG_OPP == 16, "the big cluster needs exactly 16 OPPs");

#endif	/* __MTK_CPUFREQ_B24G_BIG_H__ */
