#include <linux/delay.h>
#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/if_ether.h>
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

/* Receive address registers */
#define E1000_REG_RAL0   0x5400
#define E1000_REG_RAH0   0x5404
#define E1000_RAH_AV     (1U << 31)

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

/* Transmit descriptor command bits */
#define E1000_TXD_CMD_EOP      (1U << 0)
#define E1000_TXD_CMD_IFCS     (1U << 1)
#define E1000_TXD_CMD_RS       (1U << 3)

/* Transmit descriptor status bits */
#define E1000_TXD_STAT_DD      (1U << 0)

/* Test frame EtherType */
#define E1000_TEST_ETHERTYPE   0x88B5

/*
 * Allocate and configure the transmit descriptor ring.
 *
 * This function does not transmit packets.
 * It prepares the DMA descriptor ring and enables
 * the transmit unit.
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

    memset(ring->desc, 0, ring_size);

    dev_info(&pdev->dev,
             "TX ring allocated: virtual=%p, DMA=%pad, size=%zu\n",
             ring->desc, &ring->dma, ring_size);

    /* Make descriptor initialization visible to the device */
    dma_wmb();

    /* Program descriptor ring base address */
    e1000_write_reg(adapter, E1000_REG_TDBAL,
                    lower_32_bits(ring->dma));

    e1000_write_reg(adapter, E1000_REG_TDBAH,
                    upper_32_bits(ring->dma));

    /* Program descriptor ring length in bytes */
    e1000_write_reg(adapter, E1000_REG_TDLEN,
                    (u32)ring_size);

    /* Initialize hardware head and tail indices */
    e1000_write_reg(adapter, E1000_REG_TDH, 0);
    e1000_write_reg(adapter, E1000_REG_TDT, 0);

    /* Configure transmit inter-packet gap for copper */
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

    /* Read back programmed registers */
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

/*
 * Transmit one test Ethernet frame.
 *
 * Uses descriptor 0 and waits for the hardware to
 * set the DD (Descriptor Done) status bit.
 */
int e1000_tx_test(struct pci_dev *pdev,
                  struct e1000_adapter *adapter)
{
    struct e1000_tx_ring *ring = &adapter->tx_ring;
    struct e1000_tx_desc *desc;
    u32 ral;
    u32 rah;
    u8 *frame;
    u8 status;
    unsigned int i;
    static const u8 payload[] = "Advanced OS e1000 TX test";

    if (!ring->desc || ring->count == 0)
        return -EINVAL;

    dev_info(&pdev->dev, "Preparing test Ethernet frame\n");

    /*
     * Read the NIC's MAC address from Receive Address Register 0.
     *
     * RAL0 contains MAC bytes 0-3.
     * RAH0 contains MAC bytes 4-5 and the address-valid bit.
     */
    ral = e1000_read_reg(adapter, E1000_REG_RAL0);
    rah = e1000_read_reg(adapter, E1000_REG_RAH0);

    if (!(rah & E1000_RAH_AV)) {
        dev_err(&pdev->dev,
                "Receive Address Register 0 is not valid\n");
        return -ENODEV;
    }

    /* Allocate a DMA-coherent buffer for the Ethernet frame */
    ring->buffer_size = ETH_ZLEN;

    ring->buffer = dma_alloc_coherent(&pdev->dev,
                                      ring->buffer_size,
                                      &ring->buffer_dma,
                                      GFP_KERNEL);
    if (!ring->buffer) {
        dev_err(&pdev->dev,
                "Failed to allocate TX packet buffer\n");
        ring->buffer_size = 0;
        return -ENOMEM;
    }

    frame = ring->buffer;

    /* Clear the entire frame, including Ethernet padding */
    memset(frame, 0, ring->buffer_size);

    /* Destination MAC: broadcast */
    memset(frame, 0xFF, ETH_ALEN);

    /* Source MAC: read from RAL0 and RAH0 */
    frame[6]  = (u8)(ral & 0xFF);
    frame[7]  = (u8)((ral >> 8) & 0xFF);
    frame[8]  = (u8)((ral >> 16) & 0xFF);
    frame[9]  = (u8)((ral >> 24) & 0xFF);
    frame[10] = (u8)(rah & 0xFF);
    frame[11] = (u8)((rah >> 8) & 0xFF);

    /* EtherType: 0x88B5 */
    frame[12] = (u8)(E1000_TEST_ETHERTYPE >> 8);
    frame[13] = (u8)(E1000_TEST_ETHERTYPE & 0xFF);

    /* Test payload; remaining bytes are zero padding */
    memcpy(frame + ETH_HLEN, payload, sizeof(payload) - 1);

    dev_info(&pdev->dev,
             "Test frame: source MAC %pM, length %u bytes\n",
             frame + ETH_ALEN, (unsigned int)ETH_ZLEN);

    /* Use the first descriptor in the ring */
    desc = &ring->desc[0];

    desc->buffer_addr = cpu_to_le64(ring->buffer_dma);
    desc->length = cpu_to_le16(ETH_ZLEN);
    desc->cso = 0;
    desc->cmd = E1000_TXD_CMD_EOP |
                E1000_TXD_CMD_IFCS |
                E1000_TXD_CMD_RS;
    desc->status = 0;
    desc->css = 0;
    desc->special = 0;

    /*
     * Ensure the frame and descriptor contents are visible
     * to the device before notifying it.
     */
    dma_wmb();

    dev_info(&pdev->dev,
             "Submitting test frame using TX descriptor 0\n");

    /* Advance the tail to make descriptor 0 available to hardware */
    e1000_write_reg(adapter, E1000_REG_TDT, 1);

    /* Read back TDT to flush the posted MMIO write */
    e1000_read_reg(adapter, E1000_REG_TDT);

    /*
     * Poll the descriptor's DD bit.
     * Sleep between checks rather than busy-waiting.
     */
    for (i = 0; i < 1000; i++) {
        status = READ_ONCE(desc->status);

        if (status & E1000_TXD_STAT_DD) {
            /* Ensure descriptor writeback is visible to the CPU */
            dma_rmb();

            dev_info(&pdev->dev,
                     "Test frame transmitted successfully; "
                     "descriptor status=0x%02x\n",
                     desc->status);

            return 0;
        }

        usleep_range(1000, 1500);
    }

    dev_err(&pdev->dev,
            "TX test timed out; descriptor status=0x%02x\n",
            READ_ONCE(desc->status));

    dev_err(&pdev->dev,
        "TX registers: TDH=%u, TDT=%u, TCTL=0x%08x\n",
        e1000_read_reg(adapter, E1000_REG_TDH),
        e1000_read_reg(adapter, E1000_REG_TDT),
        e1000_read_reg(adapter, E1000_REG_TCTL));

    dev_err(&pdev->dev,
        "Device registers: STATUS=0x%08x, CTRL=0x%08x\n",
        e1000_read_reg(adapter, E1000_REG_STATUS),
        e1000_read_reg(adapter, E1000_REG_CTRL));
    return -ETIMEDOUT;
}

/* Release transmit DMA resources */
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

    /* Release the test packet buffer */
    if (ring->buffer) {
        dma_free_coherent(&pdev->dev,
                          ring->buffer_size,
                          ring->buffer,
                          ring->buffer_dma);

        ring->buffer = NULL;
        ring->buffer_dma = 0;
        ring->buffer_size = 0;
    }

    /* Release the descriptor ring */
    dma_free_coherent(&pdev->dev,
                      ring_size,
                      ring->desc,
                      ring->dma);

    ring->desc = NULL;
    ring->dma = 0;
    ring->count = 0;

    dev_info(&pdev->dev, "TX DMA resources released\n");
}
