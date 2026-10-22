#include <linux/init.h>
#include <linux/of.h>
#include <linux/phy.h>
#include <asm/io.h>

#include "memmap.h"
#include "setup.h"

static int tangox_phy_init(struct phy_device *phydev)
{
	int err;

	pr_info("tangox: applying Popcorn Hour VSC8601 RGMII skew tuning...\n");

	/* Extended Page 1: Configure RGMII clock-to-data skew (28E = 0xA036) */
	err = phy_write(phydev, 31, 1);
	if (!err) {
		phy_write(phydev, 16, 0x0000);
		phy_write(phydev, 17, 0x9000);
		phy_write(phydev, 18, 0x0048);
		phy_write(phydev, 28, 0xa036);
		phy_write(phydev, 29, 0x1000);
	}
	phy_write(phydev, 31, 0);

	/* Standard Page 0, Reg 23: Enable RGMII mode & clock skew (0x1100 matching stock) */
	phy_write(phydev, 23, 0x1100);

	pr_info("tangox: VSC8601 RGMII skew (28E=0xa036, 23=0x1100) applied successfully!\n");
	return 0;
}

static void __init tangox_enet_set_bw(void __iomem *reg)
{
	u32 val = readl(reg);
	val = (val & ~0xff) | 0x18;
	writel(val, reg);
}

static int __init tangox_enet_setup(void)
{
	void __iomem *ctl = ioremap(SYS_BASE + 0x130, 8);
	int i;

	for (i = 0; i < 2; i++)
		tangox_enet_set_bw(ctl + i * 4);

	iounmap(ctl);

	if (of_machine_is_compatible("syabas,pch-c200") ||
	    of_machine_is_compatible("syabas,pch-a210")) {
		pr_info("PCH Ethernet PHY fixup enabled\n");
		phy_register_fixup_for_uid(0x00070420, 0xfffffff0,
					   tangox_phy_init);
	}

	return 0;
}
arch_initcall(tangox_enet_setup);
