#ifndef E1000_HW_H
#define E1000_HW_H

#include <linux/io.h>
#include <linux/pci.h>

#include "e1000_tx.h"

/* e1000 register offsets */
#define E1000_REG_CTRL    0x0000
#define E1000_REG_STATUS  0x0008
#define E1000_REG_ICR     0x00C0
#define E1000_REG_IMC     0x00D8

#define E1000_CTRL_RST    (1U << 26)
#define E1000_CTRL_SLU    (1U << 6)
#define E1000_STATUS_LU   (1U << 1)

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

int e1000_reset_hw(struct pci_dev *pdev,
                   struct e1000_adapter *adapter);

#endif
