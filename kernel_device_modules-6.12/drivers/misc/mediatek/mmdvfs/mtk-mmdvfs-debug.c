// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2021 MediaTek Inc.
 */

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/regulator/consumer.h>

#include "mtk-mmdvfs-debug.h"

struct mmdvfs_debug_ops ops;

void mmdvfs_debug_ops_set(struct mmdvfs_debug_ops *_ops)
{
	ops = *_ops;
}
EXPORT_SYMBOL_GPL(mmdvfs_debug_ops_set);

int mtk_mmdvfs_debug_force_vcore_notify(const u32 val)
{
	if (!ops.force_vcore_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return -EINVAL;
	}

	return ops.force_vcore_fp(val);
}
EXPORT_SYMBOL_GPL(mtk_mmdvfs_debug_force_vcore_notify);

struct mmdvfs_res_mbrain_debug_ops *get_mmdvfs_mbrain_usr_dbg_ops(void)
{
	if (!ops.mmdvfs_mbrain_usr_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return NULL;
	}

	return ops.mmdvfs_mbrain_usr_fp();
}
EXPORT_SYMBOL_GPL(get_mmdvfs_mbrain_usr_dbg_ops);

struct mmdvfs_res_mbrain_debug_ops *get_mmdvfs_mbrain_dbg_ops(void)
{
	if (!ops.mmdvfs_mbrain_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return NULL;
	}

	return ops.mmdvfs_mbrain_fp();
}
EXPORT_SYMBOL_GPL(get_mmdvfs_mbrain_dbg_ops);

int mmdvfs_debug_status_dump(struct seq_file *file)
{
	if (!ops.status_dump_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return -EINVAL;
	}

	return ops.status_dump_fp(file);
}
EXPORT_SYMBOL_GPL(mmdvfs_debug_status_dump);

int mmdvfs_stop_record(void)
{
	if (!ops.record_snapshot_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return -EINVAL;
	}

	return ops.record_snapshot_fp();
}
EXPORT_SYMBOL_GPL(mmdvfs_stop_record);

static int mmdvfs_debug_set_force_step(const char *val, const struct kernel_param *kp)
{
	if (!ops.force_step_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return -EINVAL;
	}

	return ops.force_step_fp(val, kp);
}

static const struct kernel_param_ops mmdvfs_debug_set_force_step_ops = {
	.set = mmdvfs_debug_set_force_step,
};
module_param_cb(force_step, &mmdvfs_debug_set_force_step_ops, NULL, 0644);
MODULE_PARM_DESC(force_step, "force mmdvfs to specified step");

static int mmdvfs_debug_set_vote_step(const char *val, const struct kernel_param *kp)
{
	if (!ops.vote_step_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return -EINVAL;
	}

	return ops.vote_step_fp(val, kp);
}

static const struct kernel_param_ops mmdvfs_debug_set_vote_step_ops = {
	.set = mmdvfs_debug_set_vote_step,
};
module_param_cb(vote_step, &mmdvfs_debug_set_vote_step_ops, NULL, 0644);
MODULE_PARM_DESC(vote_step, "vote mmdvfs to specified step");

static int mmdvfs_debug_ap_set_rate(const char *val, const struct kernel_param *kp)
{
	if (!ops.ap_set_rate_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return -EINVAL;
	}

	return ops.ap_set_rate_fp(val, kp);
}

static const struct kernel_param_ops mmdvfs_debug_ap_set_rate_ops = {
	.set = mmdvfs_debug_ap_set_rate,
};
module_param_cb(ap_set_rate, &mmdvfs_debug_ap_set_rate_ops, NULL, 0644);
MODULE_PARM_DESC(ap_set_rate, "set rate from dummy ap user");

int mtk_mmdvfs_debug_release_step0(void)
{
	if (!ops.release_step_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return -EINVAL;
	}

	ops.release_step_fp();
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_mmdvfs_debug_release_step0);

static int mmdvfs_debug_set_ftrace(const char *val,
	const struct kernel_param *kp)
{
	if (!ops.mmdvfs_ftrace_fp) {
		pr_notice("[mmdvfs_dbg][dbg]%s:%d: without fp\n", __func__, __LINE__);
		return -EINVAL;
	}

	return ops.mmdvfs_ftrace_fp(val, kp);
}
static const struct kernel_param_ops mmdvfs_debug_set_ftrace_ops = {
	.set = mmdvfs_debug_set_ftrace,
};
module_param_cb(ftrace, &mmdvfs_debug_set_ftrace_ops, NULL, 0644);
MODULE_PARM_DESC(ftrace, "mmdvfs ftrace log");

#if !IS_ENABLED(CONFIG_MTK_TINYSYS_VCP_SUPPORT)
/*
 * Without a VCP the v3 and v5 drivers are not built, and with them went what 6.6's driver did for a mux that vcore
 * controls: hold vcore at the dts' force-step0 from early boot until the display driver has its own request in
 * (mmqos-hrt.c calls mtk_mmdvfs_debug_release_step0() then). The bootloader's picture is on the screen meanwhile,
 * and at a lower vcore the DSI runs out of data: static on the logo.
 */
static struct regulator *step0_reg;

static void mmdvfs_debug_v1_release_step0(void)
{
	regulator_set_voltage(step0_reg, 0, INT_MAX);
}

static int mmdvfs_debug_v1_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct mmdvfs_debug_ops v1_ops = { };
	struct regulator *reg;
	u32 step0, release = 0;
	int cnt, uv, ret;

	ret = of_property_read_u32(dev->of_node, "force-step0", &step0);
	if (ret)
		return dev_err_probe(dev, ret, "no force-step0\n");

	/* defers until the regulator is there, so the hold is never skipped */
	reg = devm_regulator_get(dev, "dvfsrc-vcore");
	if (IS_ERR(reg))
		return dev_err_probe(dev, PTR_ERR(reg), "no dvfsrc-vcore\n");

	cnt = regulator_count_voltages(reg);
	if (cnt < 0)
		return dev_err_probe(dev, cnt, "cannot count dvfsrc-vcore's voltages\n");
	if (step0 >= cnt)
		return dev_err_probe(dev, -EINVAL, "force-step0 %u of %d voltages\n", step0, cnt);

	uv = regulator_list_voltage(reg, cnt - 1 - step0);
	if (uv <= 0)
		return dev_err_probe(dev, uv ? uv : -EINVAL, "no voltage for force-step0 %u\n", step0);

	ret = regulator_set_voltage(reg, uv, INT_MAX);
	dev_info(dev, "reg_cnt_vol:%d force_step0:%u uv:%d ret:%d\n", cnt, step0, uv, ret);
	if (ret)
		return ret;

	of_property_read_u32(dev->of_node, "release-step0", &release);
	if (release) {
		step0_reg = reg;
		v1_ops.release_step_fp = mmdvfs_debug_v1_release_step0;
		mmdvfs_debug_ops_set(&v1_ops);
	}

	return 0;
}

static const struct of_device_id of_mmdvfs_debug_v1_match_tbl[] = {
	{ .compatible = "mediatek,mmdvfs-debug" },
	{}
};
MODULE_DEVICE_TABLE(of, of_mmdvfs_debug_v1_match_tbl);

static struct platform_driver mmdvfs_debug_v1_drv = {
	.probe = mmdvfs_debug_v1_probe,
	.driver = {
		.name = "mtk-mmdvfs-debug",
		.of_match_table = of_mmdvfs_debug_v1_match_tbl,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(mmdvfs_debug_v1_drv);
#endif

MODULE_DESCRIPTION("MMDVFS Debug Driver");
MODULE_AUTHOR("Anthony Huang<anthony.huang@mediatek.com>");
MODULE_LICENSE("GPL");

