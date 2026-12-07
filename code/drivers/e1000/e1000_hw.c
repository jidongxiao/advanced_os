#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/module.h>

#include "e1000_hw.h"

/* Read a 32-bit e1000 register */
u32 e1000_read_reg(struct e1000_adapter *adapter, u32 reg)
{
    return readl(adapter->hw_addr + reg);
}

/* Write a 32-bit e1000 register */
void e1000_write_reg(struct e1000_adapter *adapter,
                     u32 reg,
                     u32 value)
{
    writel(value, adapter->hw_addr + reg);
}

/*
 * Reset the e1000 controller.
 *
 * The CTRL.RST bit is self-clearing. Poll the register
 * until the hardware indicates that the reset has completed.
 */
int e1000_reset_hw(struct pci_dev *pdev,
                   struct e1000_adapter *adapter)
{
    u32 ctrl;
    int i;

    dev_info(&pdev->dev, "Starting hardware reset\n");

    /* Mask all device interrupts */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);

    /* Clear any pending interrupt causes */
    e1000_read_reg(adapter, E1000_REG_ICR);

    /* Initiate hardware reset */
    ctrl = e1000_read_reg(adapter, E1000_REG_CTRL);
    e1000_write_reg(adapter, E1000_REG_CTRL,
                    ctrl | E1000_CTRL_RST);

    /* Flush the posted MMIO write */
    e1000_read_reg(adapter, E1000_REG_CTRL);

    msleep(5);

    /* Wait for the hardware to clear the reset bit */
    for (i = 0; i < 1000; i++) {
        ctrl = e1000_read_reg(adapter, E1000_REG_CTRL);

        if (!(ctrl & E1000_CTRL_RST))
            break;

        udelay(10);
    }

    if (ctrl & E1000_CTRL_RST) {
        dev_err(&pdev->dev, "Hardware reset timed out\n");
        return -ETIMEDOUT;
    }

    /* Mask interrupts again after reset */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);
    e1000_read_reg(adapter, E1000_REG_ICR);

    dev_info(&pdev->dev, "Hardware reset completed\n");

    return 0;
}
