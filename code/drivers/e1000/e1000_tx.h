#ifndef E1000_TX_H
#define E1000_TX_H

#include <linux/dma-mapping.h>
#include <linux/pci.h>
#include <linux/types.h>

#define E1000_TX_DESC_COUNT 8

/* Legacy 16-byte transmit descriptor */
struct e1000_tx_desc {
    __le64 buffer_addr;
    __le16 length;
    u8 cso;
    u8 cmd;
    u8 status;
    u8 css;
    __le16 special;
};

/* Transmit descriptor ring */
struct e1000_tx_ring {
    struct e1000_tx_desc *desc;
    dma_addr_t dma;
    unsigned int count;

    /* Test packet buffer */
    u8 *buffer;
    dma_addr_t buffer_dma;
    size_t buffer_size;
};

struct e1000_adapter;

int e1000_tx_init(struct pci_dev *pdev,
                  struct e1000_adapter *adapter);

int e1000_tx_test(struct pci_dev *pdev,
                  struct e1000_adapter *adapter);

void e1000_tx_cleanup(struct pci_dev *pdev,
                      struct e1000_adapter *adapter);

#endif
