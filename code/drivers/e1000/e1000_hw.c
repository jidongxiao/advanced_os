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
 * This function:
 *   1. Masks device interrupts.
 *   2. Disables the transmit and receive units.
 *   3. Waits for outstanding transactions to complete.
 *   4. Initiates a global MAC reset.
 *   5. Waits for the reset bit to clear.
 *   6. Masks interrupts and clears pending causes again.
 *
 * The PCI configuration and bus mastering configuration are
 * not intentionally changed by this function.
 */
int e1000_reset_hw(struct pci_dev *pdev,
                   struct e1000_adapter *adapter)
{
    u32 ctrl;
    int i;

    /* Register offsets used by the reset sequence. */
    #define E1000_REG_RCTL  0x0100
    #define E1000_REG_TCTL  0x0400

    /* TCTL.PSP: Pad Short Packets. */
    #define E1000_TCTL_PSP  (1U << 3)

    dev_info(&pdev->dev, "Starting hardware reset\n");

    /*
     * Step 1: Mask all device interrupts.
     */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);

    /* Clear pending interrupt causes. */
    e1000_read_reg(adapter, E1000_REG_ICR);

    /*
     * Step 2: Disable receive and transmit units.
     *
     * RCTL = 0 disables the receive unit.
     * TCTL.PSP is retained while TCTL.EN is cleared.
     */
    e1000_write_reg(adapter, E1000_REG_RCTL, 0);
    e1000_write_reg(adapter, E1000_REG_TCTL, E1000_TCTL_PSP);

    /* Flush posted MMIO writes. */
    e1000_read_reg(adapter, E1000_REG_STATUS);

    /*
     * Step 3: Allow outstanding PCI transactions to complete.
     */
    msleep(10);

    /*
     * Step 4: Initiate a global MAC reset.
     */
    ctrl = e1000_read_reg(adapter, E1000_REG_CTRL);

    e1000_write_reg(adapter, E1000_REG_CTRL,
                    ctrl | E1000_CTRL_RST);

    /* Flush the posted reset write. */
    e1000_read_reg(adapter, E1000_REG_CTRL);

    /*
     * Step 5: Wait for the hardware to clear CTRL.RST.
     *
     * The bit is expected to clear automatically.
     */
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

    /* Allow the controller to finish post-reset initialization. */
    msleep(10);

    /*
     * Step 6: Mask interrupts again after reset.
     */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);

    /* Clear any pending interrupt causes. */
    e1000_read_reg(adapter, E1000_REG_ICR);

    dev_info(&pdev->dev,
             "Hardware reset completed: CTRL=0x%08x, STATUS=0x%08x\n",
             e1000_read_reg(adapter, E1000_REG_CTRL),
             e1000_read_reg(adapter, E1000_REG_STATUS));

    return 0;
}
