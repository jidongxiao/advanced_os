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
 * Write a register using the I/O-mapped register interface.
 *
 * BAR2 + 0: register address
 * BAR2 + 4: register data
 */
static void e1000_write_reg_io(struct e1000_adapter *adapter,
                               u32 reg,
                               u32 value)
{
    iowrite32(reg, adapter->io_addr);
    iowrite32(value, adapter->io_addr + 4);
}

/*
 * Reset the e1000 controller.
 *
 * The Intel 82540EM requires I/O-mapped register access
 * when issuing the global reset.
 */
int e1000_reset_hw(struct pci_dev *pdev,
                   struct e1000_adapter *adapter)
{
    u32 ctrl;
    int i;

    #define E1000_REG_RCTL  0x0100
    #define E1000_REG_TCTL  0x0400
    #define E1000_TCTL_PSP  (1U << 3)

    dev_info(&pdev->dev, "Starting hardware reset\n");

    /*
     * Step 1: Mask all device interrupts.
     */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);
    e1000_read_reg(adapter, E1000_REG_ICR);

    /*
     * Step 2: Disable receive and transmit units.
     */
    e1000_write_reg(adapter, E1000_REG_RCTL, 0);
    e1000_write_reg(adapter, E1000_REG_TCTL,
                    E1000_TCTL_PSP);

    /* Flush posted MMIO writes. */
    e1000_read_reg(adapter, E1000_REG_STATUS);

    /*
     * Step 3: Allow outstanding transactions to complete.
     */
    msleep(10);

    /*
     * Step 4: Read the current control register.
     */
    ctrl = e1000_read_reg(adapter, E1000_REG_CTRL);

    /*
     * Step 5: Issue global reset through BAR2 I/O ports.
     *
     * This is the 82540EM-specific workaround.
     * Do not issue this reset through the ordinary
     * BAR0 MMIO write function.
     */
    dev_info(&pdev->dev,
             "Issuing global reset through I/O-mapped registers\n");

    e1000_write_reg_io(adapter,
                       E1000_REG_CTRL,
                       ctrl | E1000_CTRL_RST);

    /*
     * Step 6: Wait for CTRL.RST to clear.
     *
     * Read CTRL through BAR0 MMIO.
     */
    for (i = 0; i < 1000; i++) {
        ctrl = e1000_read_reg(adapter, E1000_REG_CTRL);

        if (!(ctrl & E1000_CTRL_RST))
            break;

        udelay(10);
    }

    if (ctrl & E1000_CTRL_RST) {
        dev_err(&pdev->dev,
                "Hardware reset timed out\n");
        return -ETIMEDOUT;
    }

    /*
     * Step 7: Allow EEPROM reload and post-reset
     * initialization to complete.
     */
    msleep(5);

    /*
     * Step 8: Mask interrupts again and clear
     * pending interrupt causes.
     */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);
    e1000_read_reg(adapter, E1000_REG_ICR);

    dev_info(&pdev->dev,
             "Hardware reset completed: CTRL=0x%08x, STATUS=0x%08x\n",
             e1000_read_reg(adapter, E1000_REG_CTRL),
             e1000_read_reg(adapter, E1000_REG_STATUS));

    return 0;
}
