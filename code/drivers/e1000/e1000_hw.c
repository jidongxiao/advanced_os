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
 * Read a PHY register through the MAC's MDIC register.
 *
 * The MDIC command is issued through BAR0. The hardware sets
 * READY when the management transaction has completed.
 */
int e1000_read_phy_reg(struct e1000_adapter *adapter,
                       u32 reg,
                       u16 *data)
{
    u32 command;
    u32 mdic;
    int i;

    if (!data || reg > 0x1f)
        return -EINVAL;

    command = E1000_MDIC_OP_READ |
              (reg << E1000_MDIC_REG_SHIFT) |
              (E1000_PHY_ADDR << E1000_MDIC_PHY_SHIFT);

    writel(command, adapter->hw_addr + E1000_REG_MDIC);

    for (i = 0; i < 1000; i++) {
        mdic = readl(adapter->hw_addr + E1000_REG_MDIC);

        if (mdic & E1000_MDIC_READY)
            break;

        udelay(10);
    }

    if (!(mdic & E1000_MDIC_READY))
        return -ETIMEDOUT;

    if (mdic & E1000_MDIC_ERROR)
        return -EIO;

    *data = (u16)(mdic & E1000_MDIC_DATA_MASK);
    return 0;
}

/*
 * Write a PHY register through the MAC's MDIC register.
 *
 * This helper is implemented for the next PHY initialization
 * checkpoint. The current probe test uses read transactions only.
 */
int e1000_write_phy_reg(struct e1000_adapter *adapter,
                        u32 reg,
                        u16 data)
{
    u32 command;
    u32 mdic;
    int i;

    if (reg > 0x1f)
        return -EINVAL;

    command = (u32)data |
              E1000_MDIC_OP_WRITE |
              (reg << E1000_MDIC_REG_SHIFT) |
              (E1000_PHY_ADDR << E1000_MDIC_PHY_SHIFT);

    writel(command, adapter->hw_addr + E1000_REG_MDIC);

    for (i = 0; i < 1000; i++) {
        mdic = readl(adapter->hw_addr + E1000_REG_MDIC);

        if (mdic & E1000_MDIC_READY)
            break;

        udelay(10);
    }

    if (!(mdic & E1000_MDIC_READY))
        return -ETIMEDOUT;

    if (mdic & E1000_MDIC_ERROR)
        return -EIO;

    return 0;
}

/*
 * Verify PHY register access without changing PHY configuration.
 * PHY Status is read twice because its Link Status bit is
 * latch-low: the second read reports the current link state.
 */
int e1000_phy_identify(struct pci_dev *pdev,
                       struct e1000_adapter *adapter)
{
    u16 phy_id1;
    u16 phy_id2;
    u16 phy_status;
    u16 phy_status_current;
    int err;

    dev_info(&pdev->dev,
             "Reading PHY registers at PHY address %u\n",
             E1000_PHY_ADDR);

    err = e1000_read_phy_reg(adapter, E1000_PHY_ID1, &phy_id1);
    if (err) {
        dev_err(&pdev->dev,
                "Failed to read PHY ID register 2: %d\n", err);
        return err;
    }

    err = e1000_read_phy_reg(adapter, E1000_PHY_ID2, &phy_id2);
    if (err) {
        dev_err(&pdev->dev,
                "Failed to read PHY ID register 3: %d\n", err);
        return err;
    }

    if ((phy_id1 == 0x0000 && phy_id2 == 0x0000) ||
        (phy_id1 == 0xffff && phy_id2 == 0xffff)) {
        dev_err(&pdev->dev,
                "Invalid PHY identifier: ID1=0x%04x ID2=0x%04x\n",
                phy_id1, phy_id2);
        return -ENODEV;
    }

    err = e1000_read_phy_reg(adapter, E1000_PHY_STATUS, &phy_status);
    if (err) {
        dev_err(&pdev->dev,
                "Failed to read PHY Status register: %d\n", err);
        return err;
    }

    err = e1000_read_phy_reg(adapter, E1000_PHY_STATUS,
                             &phy_status_current);
    if (err) {
        dev_err(&pdev->dev,
                "Failed to read PHY Status register a second time: %d\n",
                err);
        return err;
    }

    dev_info(&pdev->dev,
             "PHY ID: ID1=0x%04x ID2=0x%04x\n",
             phy_id1, phy_id2);
    dev_info(&pdev->dev,
             "PHY Status: first=0x%04x current=0x%04x link=%s\n",
             phy_status, phy_status_current,
             (phy_status_current & (1U << 2)) ? "up" : "down");

    return 0;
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

    /* Mask all device interrupts and clear pending causes. */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);
    e1000_read_reg(adapter, E1000_REG_ICR);

    /* Disable receive and transmit units. */
    e1000_write_reg(adapter, E1000_REG_RCTL, 0);
    e1000_write_reg(adapter, E1000_REG_TCTL, E1000_TCTL_PSP);
    e1000_read_reg(adapter, E1000_REG_STATUS);

    /* Allow outstanding transactions to complete. */
    msleep(10);

    ctrl = e1000_read_reg(adapter, E1000_REG_CTRL);

    dev_info(&pdev->dev,
             "Issuing global reset through I/O-mapped registers\n");
    e1000_write_reg_io(adapter, E1000_REG_CTRL,
                       ctrl | E1000_CTRL_RST);

    /* Wait for CTRL.RST to clear. */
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

    /* Allow EEPROM reload and post-reset initialization. */
    msleep(5);

    /* Mask interrupts again and clear pending causes. */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);
    e1000_read_reg(adapter, E1000_REG_ICR);

    dev_info(&pdev->dev,
             "Hardware reset completed: CTRL=0x%08x, STATUS=0x%08x\n",
             e1000_read_reg(adapter, E1000_REG_CTRL),
             e1000_read_reg(adapter, E1000_REG_STATUS));

    return 0;
}
