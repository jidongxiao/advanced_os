#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/string.h>

#include "e1000_hw.h"
#include "e1000_tx.h"

/* Transmit register offsets */
#define E1000_REG_TCTL   0x0400
#define E1000_REG_TIPG   0x0410
#define E1000_REG_TDBAL  0x3800
#define E1000_REG_TDBAH  0x3804
#define E1000_REG_TDLEN  0x3808
#define E1000_REG_TDH    0x3810
#define E1000_REG_TDT    0x3818

/* TCTL bits and fields */
#define E1000_TCTL_EN          (1U << 1)
#define E1000_TCTL_PSP         (1U << 3)
#define E1000_TCTL_CT_SHIFT    4
#define E1000_TCTL_CT_MASK     (0xFFU << E1000_TCTL_CT_SHIFT)
#define E1000_TCTL_COLD_SHIFT  12
#define E1000_TCTL_COLD_MASK   (0x3FFU << E1000_TCTL_COLD_SHIFT)

/* TIPG fields */
#define E1000_TIPG_IPGT        10
#define E1000_TIPG_IPGR1       (8U << 10)
#define E1000_TIPG_IPGR2       (6U << 20)

/*
 * Allocate and configure the transmit descriptor ring.
 *
 * This function does not transmit packets. It only prepares
 * the DMA descriptor ring and enables the transmit unit.
 */
int e1000_tx_init(struct pci_dev *pdev,
                  struct e1000_adapter *adapter)
{
    struct e1000_tx_ring *ring = &adapter->tx_ring;
    size_t ring_size;
    u32 tctl;

    BUILD_BUG_ON(sizeof(struct e1000_tx_desc) != 16);

    ring->count = E1000_TX_DESC_COUNT;
    ring_size = ring->count * sizeof(struct e1000_tx_desc);

    dev_info(&pdev->dev,
             "Initializing TX descriptor ring (%u descriptors)\n",
             ring->count);

    /* Disable the transmitter while configuring the ring */
    tctl = e1000_read_reg(adapter, E1000_REG_TCTL);
    e1000_write_reg(adapter, E1000_REG_TCTL,
                    tctl & ~E1000_TCTL_EN);

    /* Allocate DMA-coherent memory for the descriptor ring */
    ring->desc = dma_alloc_coherent(&pdev->dev,
                                    ring_size,
                                    &ring->dma,
                                    GFP_KERNEL);
    if (!ring->desc) {
        dev_err(&pdev->dev,
                "Failed to allocate TX descriptor ring\n");
        ring->count = 0;
        return -ENOMEM;
    }

    /* Initialize all descriptors to zero */
    memset(ring->desc, 0, ring_size);

    dev_info(&pdev->dev,
             "TX ring allocated: virtual=%p, DMA=%pad, size=%zu\n",
             ring->desc, &ring->dma, ring_size);

    /*
     * Ensure descriptor initialization is visible before
     * the hardware is given the ring address.
     */
    dma_wmb();

    /* Program the descriptor ring base address */
    e1000_write_reg(adapter, E1000_REG_TDBAL,
                    lower_32_bits(ring->dma));

    e1000_write_reg(adapter, E1000_REG_TDBAH,
                    upper_32_bits(ring->dma));

    /* Program the descriptor ring length in bytes */
    e1000_write_reg(adapter, E1000_REG_TDLEN,
                    (u32)ring_size);

    /* Initialize hardware head and tail indices */
    e1000_write_reg(adapter, E1000_REG_TDH, 0);
    e1000_write_reg(adapter, E1000_REG_TDT, 0);

    /* Configure the transmit inter-packet gap for copper */
    e1000_write_reg(adapter, E1000_REG_TIPG,
                    E1000_TIPG_IPGT |
                    E1000_TIPG_IPGR1 |
                    E1000_TIPG_IPGR2);

    /*
     * Configure and enable the transmit unit.
     *
     * CT   = 15: collision threshold
     * COLD = 64: collision distance
     */
    tctl = e1000_read_reg(adapter, E1000_REG_TCTL);

    tctl &= ~(E1000_TCTL_CT_MASK |
              E1000_TCTL_COLD_MASK);

    tctl |= E1000_TCTL_EN |
            E1000_TCTL_PSP |
            (15U << E1000_TCTL_CT_SHIFT) |
            (64U << E1000_TCTL_COLD_SHIFT);

    e1000_write_reg(adapter, E1000_REG_TCTL, tctl);

    /* Read back the programmed registers */
    dev_info(&pdev->dev,
             "TDBAL: 0x%08x\n",
             e1000_read_reg(adapter, E1000_REG_TDBAL));

    dev_info(&pdev->dev,
             "TDBAH: 0x%08x\n",
             e1000_read_reg(adapter, E1000_REG_TDBAH));

    dev_info(&pdev->dev,
             "TDLEN: %u\n",
             e1000_read_reg(adapter, E1000_REG_TDLEN));

    dev_info(&pdev->dev,
             "TDH: %u, TDT: %u\n",
             e1000_read_reg(adapter, E1000_REG_TDH),
             e1000_read_reg(adapter, E1000_REG_TDT));

    dev_info(&pdev->dev,
             "TIPG: 0x%08x, TCTL: 0x%08x\n",
             e1000_read_reg(adapter, E1000_REG_TIPG),
             e1000_read_reg(adapter, E1000_REG_TCTL));

    dev_info(&pdev->dev,
             "TX descriptor ring initialized successfully\n");

    return 0;
}

/* Release the transmit descriptor ring */
void e1000_tx_cleanup(struct pci_dev *pdev,
                      struct e1000_adapter *adapter)
{
    struct e1000_tx_ring *ring = &adapter->tx_ring;
    size_t ring_size;

    if (!ring->desc)
        return;

    ring_size = ring->count * sizeof(struct e1000_tx_desc);

    /* Disable the transmitter before releasing DMA memory */
    if (adapter->hw_addr) {
        u32 tctl = e1000_read_reg(adapter, E1000_REG_TCTL);

        e1000_write_reg(adapter, E1000_REG_TCTL,
                        tctl & ~E1000_TCTL_EN);

        /* Flush the posted MMIO write */
        e1000_read_reg(adapter, E1000_REG_TCTL);

        e1000_write_reg(adapter, E1000_REG_TDLEN, 0);
    }

    dma_free_coherent(&pdev->dev,
                      ring_size,
                      ring->desc,
                      ring->dma);

    ring->desc = NULL;
    ring->dma = 0;
    ring->count = 0;

    dev_info(&pdev->dev, "TX descriptor ring released\n");
}
