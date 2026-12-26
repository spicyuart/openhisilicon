// SPDX-License-Identifier: GPL-2.0
/*
 * open_pm_stub: registers the PM module (OT_ID_PM, 0x3a) with open_base and
 * does nothing else.
 *
 * Why it exists: MPI sys init (ioctl on /dev/sys, sys_ioctl_user_init) calls
 * cmpi_init_modules(), which fails with "please load ot_pm.ko!" when no module
 * with OT_ID_PM is registered. The caller then sees ERR_SYS_BUSY (0xA0028022).
 * The vendor open_pm satisfies that, but its init (pm_common_init) also sets
 * the core/cpu/npu voltage through the SVB PWM duty and starts a temperature
 * compensation thread before it registers. On a Hi3516CV610 board whose
 * PWM-to-regulator wiring differs from the demo board, that hard-froze the
 * board at modprobe time. The vendor module has no parameter
 * to skip the voltage setup.
 *
 * What it does not do: no voltage, frequency or temperature control, and no
 * PM export functions (export_funcs is NULL), so a module that asks
 * cmpi_get_module_func_by_id(OT_ID_PM) gets NULL. The state and notify
 * callbacks do nothing. The SoC then stays at the
 * voltage the bootloader left it at.
 *
 * Load this instead of open_pm, never together: both claim OT_ID_PM.
 */
#include <linux/module.h>

#include "mod_ext.h"

static td_s32 pm_stub_mod_init(td_void *arg)
{
	return 0;
}

static td_void pm_stub_mod_exit(td_void)
{
}

/* open_base may poll or notify every registered module; the stub is never busy. */
static td_void pm_stub_query_state(mod_state *state)
{
	*state = MOD_STATE_FREE;
}

static td_void pm_stub_notify(mod_notice_id notice_id)
{
}

/* cmpi_register_module() rejects a module whose checker returns another value. */
static td_u32 pm_stub_ver_checker(td_void)
{
	return VERSION_MAGIC;
}

static umap_module g_pm_stub = {
	.mod_name = "pm",
	.mod_id = OT_ID_PM,
	.pfn_init = pm_stub_mod_init,
	.pfn_exit = pm_stub_mod_exit,
	.pfn_query_state = pm_stub_query_state,
	.pfn_notify = pm_stub_notify,
	.pfn_ver_checker = pm_stub_ver_checker,
};

static int __init pm_stub_init(void)
{
	int ret = cmpi_register_module(&g_pm_stub);

	pr_info("load pm_stub.ko ....%s (%d)\n", ret ? "fail!" : "OK!", ret);
	return ret;
}

static void __exit pm_stub_exit(void)
{
	cmpi_unregister_module(OT_ID_PM);
}

module_init(pm_stub_init);
module_exit(pm_stub_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("PM module-id stub for Hi3516CV6xx, no voltage control");
