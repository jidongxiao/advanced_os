#ifndef E1000_HW_H
#define E1000_HW_H

#include <linux/io.h>
#include <linux/pci.h>

#include "e1000_tx.h"

/* e1000 register offsets */
#define E1000_REG_CTRL    0x0000
#define E1000_REG_STATUS  0x0008
#define E1000_REG_MDIC    0x0020
#define E1000_REG_ICR     0x00C0
#define E1000_REG_IMC     0x00D8

#define E1000_CTRL_RST    (1U << 26)
#define E1000_CTRL_SLU    (1U << 6)
#define E1000_STATUS_LU   (1U << 1)

/* MDIC register fields */
#define E1000_MDIC_DATA_MASK  0x0000FFFF
#define E1000_MDIC_REG_SHIFT  16
#define E1000_MDIC_PHY_SHIFT  21
#define E1000_MDIC_OP_WRITE   (1U << 26)
#define E1000_MDIC_OP_READ    (2U << 26)
#define E1000_MDIC_READY      (1U << 28)
#define E1000_MDIC_ERROR      (1U << 30)

#define E1000_PHY_ADDR        1
#define E1000_PHY_CTRL        0
#define E1000_PHY_STATUS      1
#define E1000_PHY_ID1         2
#define E1000_PHY_ID2         3

/* Per-device data */
struct e1000_adapter {
    void __iomem *hw_addr;
    void __iomem *io_addr;
    struct e1000_tx_ring tx_ring;
};

u32 e1000_read_reg(struct e1000_adapter *adapter, u32 reg);

void e1000_write_reg(struct e1000_adapter *adapter,
                     u32 reg,
                     u32 value);

int e1000_read_phy_reg(struct e1000_adapter *adapter,
                       u32 reg,
                       u16 *data);

int e1000_write_phy_reg(struct e1000_adapter *adapter,
                        u32 reg,
                        u16 data);

int e1000_phy_identify(struct pci_dev *pdev,
                       struct e1000_adapter *adapter);

int e1000_reset_hw(struct pci_dev *pdev,
                   struct e1000_adapter *adapter);

#endif
