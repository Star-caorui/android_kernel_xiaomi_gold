/* SPDX-License-Identifier: GPL-2.0 */
/*
 * The OPPs of the big cluster (MT_CPU_DVFS_L) at CPU_LEVEL_2 (B24G)
 *
 * The one place that says which 16 OPPs these are. The cpufreq table and the
 * table the MCUPM firmware reads are generated from it, so their rows can not
 * come apart.
 */

#ifndef __MTK_CPUFREQ_B24G_BIG_H__
#define __MTK_CPUFREQ_B24G_BIG_H__

/*
 * ROW(khz, volt, pos_div), highest frequency first
 *
 * khz:		a plain number, the enum below is named after it
 * volt:	sign-off voltage in 10 uV. The EEM driver hands it to the firmware as
 *		the OPP's original voltage
 * pos_div:	post divider of the PLL (the clock divider is always 1)
 */
#define MT6833_B24G_BIG_OPPS(ROW)	\
	ROW(2400000, 105000, 1)	\
	ROW(2306000, 103125, 1)	\
	ROW(2203000, 101250, 1)	\
	ROW(2118000,  99375, 1)	\
	ROW(1993000,  96875, 1)	\
	ROW(1837000,  93750, 1)	\
	ROW(1650000,  90000, 2)	\
	ROW(1534000,  86875, 2)	\
	ROW(1418000,  83750, 2)	\
	ROW(1274000,  80000, 2)	\
	ROW(1129000,  75625, 2)	\
	ROW(1042000,  73750, 2)	\
	ROW( 985000,  71875, 2)	\
	ROW( 898000,  69375, 2)	\
	ROW( 840000,  68125, 4)	\
	ROW( 725000,  65000, 4)

/* B24G_BIG_<khz>: the index of an OPP, 0 is the highest */
#define B24G_BIG_IDX(khz, ...)	B24G_BIG_##khz,
enum b24g_big_opp {
	MT6833_B24G_BIG_OPPS(B24G_BIG_IDX)
	NR_B24G_BIG_OPP,
};

/* the firmware's table and the EEM driver have 16 rows */
_Static_assert(NR_B24G_BIG_OPP == 16, "the big cluster needs exactly 16 OPPs");

#endif	/* __MTK_CPUFREQ_B24G_BIG_H__ */
