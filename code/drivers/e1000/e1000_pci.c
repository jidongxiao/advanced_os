#include <linux/module.h>
#include <linux/pci.h>
#include <linux/slab.h>
#include <linux/dma-mapping.h>
#include <linux/io.h>

#include "e1000_hw.h"
#include "e1000_tx.h"

/* Intel 82540EM Gigabit Ethernet Controller */
#define E1000_VENDOR_ID 0x8086
#define E1000_DEVICE_ID 0x100e

/*
 * This educational driver supports only the Intel 82540EM.
 */
static const struct pci_device_id e1000_id_table[] = {
    { PCI_DEVICE(E1000_VENDOR_ID, E1000_DEVICE_ID) },
    { 0, }
};

MODULE_DEVICE_TABLE(pci, e1000_id_table);

/* Called when a matching PCI device is bound to this driver */
static int e1000_probe(struct pci_dev *pdev,
                       const struct pci_device_id *id)
{
    struct e1000_adapter *adapter;
    resource_size_t bar_size;
    u32 ctrl;
    u32 status;
    int err;
    int bar;

    dev_info(&pdev->dev,
             "e1000_probe() called for device %s\n",
             pci_name(pdev));

    /* Enable the PCI device */
    err = pci_enable_device(pdev);
    if (err) {
        dev_err(&pdev->dev, "Failed to enable PCI device\n");
        return err;
    }

    /* Request ownership of the PCI resources */
    err = pci_request_regions(pdev, "my_e1000");
    if (err) {
        dev_err(&pdev->dev, "Failed to request PCI regions\n");
        goto err_disable;
    }

    /* Display the PCI resources */
    for (bar = 0; bar < PCI_STD_NUM_BARS; bar++) {
        unsigned long flags = pci_resource_flags(pdev, bar);

        if (!(flags & (IORESOURCE_MEM | IORESOURCE_IO)))
            continue;

        dev_info(&pdev->dev,
                 "BAR%d: %s, start=%#llx, end=%#llx, size=%#llx\n",
                 bar,
                 (flags & IORESOURCE_MEM) ? "MMIO" : "I/O",
                 (unsigned long long)pci_resource_start(pdev, bar),
                 (unsigned long long)pci_resource_end(pdev, bar),
                 (unsigned long long)pci_resource_len(pdev, bar));
    }

    /* BAR0 must be an MMIO region */
    if (!(pci_resource_flags(pdev, 0) & IORESOURCE_MEM)) {
        dev_err(&pdev->dev, "BAR0 is not an MMIO region\n");
        err = -ENODEV;
        goto err_release_regions;
    }

    bar_size = pci_resource_len(pdev, 0);
    if (bar_size == 0) {
        dev_err(&pdev->dev, "BAR0 has zero length\n");
        err = -ENODEV;
        goto err_release_regions;
    }

    /* Allocate per-device data */
    adapter = kzalloc(sizeof(*adapter), GFP_KERNEL);
    if (!adapter) {
        dev_err(&pdev->dev,
                "Failed to allocate adapter structure\n");
        err = -ENOMEM;
        goto err_release_regions;
    }

    /* Map BAR0: MMIO register space */
    adapter->hw_addr = pci_iomap(pdev, 0, 0);
    if (!adapter->hw_addr) {
        dev_err(&pdev->dev, "Failed to map BAR0\n");
        err = -ENOMEM;
        goto err_free_adapter;
    }

    pci_set_drvdata(pdev, adapter);

    dev_info(&pdev->dev,
             "BAR0 mapped: virtual address=%p, size=%#llx\n",
             adapter->hw_addr,
             (unsigned long long)bar_size);

    /*
     * BAR2 provides the I/O-mapped register interface.
     *
     * The first 4 bytes are the register address port.
     * The next 4 bytes are the register data port.
     */
    if (!(pci_resource_flags(pdev, 2) & IORESOURCE_IO) ||
        pci_resource_len(pdev, 2) < 8) {
        dev_err(&pdev->dev,
                "BAR2 is not a valid 8-byte I/O resource\n");
        err = -ENODEV;
        goto err_unmap;
    }

    adapter->io_addr = pci_iomap(pdev, 2, 0);
    if (!adapter->io_addr) {
        dev_err(&pdev->dev,
                "Failed to map BAR2 I/O resource\n");
        err = -ENOMEM;
        goto err_unmap;
    }

    dev_info(&pdev->dev,
             "BAR2 I/O mapped: virtual address=%p\n",
             adapter->io_addr);

    /*
     * This 82540EM uses conventional PCI, not PCI-X.
     *
     * Restrict DMA addresses to 32 bits. The Linux e1000
     * driver also uses this restriction for non-PCI-X
     * adapters because some 32-bit adapters can hang
     * when given 64-bit DMA addresses.
     */
    err = dma_set_mask_and_coherent(&pdev->dev,
                                    DMA_BIT_MASK(32));
    if (err) {
        dev_err(&pdev->dev,
                "Failed to configure 32-bit DMA addressing\n");
        goto err_unmap;
    }

    dev_info(&pdev->dev,
             "Configured 32-bit DMA addressing\n");

    /* Allow the device to initiate PCI bus-master DMA */
    pci_set_master(pdev);

    /* Reset the hardware */
    err = e1000_reset_hw(pdev, adapter);
    if (err)
        goto err_clear_master;

    /* Initialize the transmit descriptor ring */
    err = e1000_tx_init(pdev, adapter);
    if (err)
        goto err_tx_cleanup;

    /* Transmit one test Ethernet frame */
    err = e1000_tx_test(pdev, adapter);
    if (err)
        goto err_tx_cleanup;

    /* Read registers after initialization */
    ctrl = e1000_read_reg(adapter, E1000_REG_CTRL);
    status = e1000_read_reg(adapter, E1000_REG_STATUS);

    dev_info(&pdev->dev,
             "CTRL register after initialization: 0x%08x\n",
             ctrl);

    dev_info(&pdev->dev,
             "STATUS register after initialization: 0x%08x\n",
             status);

    return 0;

err_tx_cleanup:
    e1000_tx_cleanup(pdev, adapter);

err_clear_master:
    pci_clear_master(pdev);

err_unmap:
    if (adapter->io_addr)
        pci_iounmap(pdev, adapter->io_addr);

    if (adapter->hw_addr)
        pci_iounmap(pdev, adapter->hw_addr);

    pci_set_drvdata(pdev, NULL);

err_free_adapter:
    kfree(adapter);

err_release_regions:
    pci_release_regions(pdev);

err_disable:
    pci_disable_device(pdev);
    return err;
}

/* Called when the device is removed or unbound */
static void e1000_remove(struct pci_dev *pdev)
{
    struct e1000_adapter *adapter = pci_get_drvdata(pdev);

    dev_info(&pdev->dev,
             "e1000_remove() called for device %s\n",
             pci_name(pdev));

    if (adapter) {
        /* Release TX DMA resources */
        e1000_tx_cleanup(pdev, adapter);

        /* Disable PCI bus mastering */
        pci_clear_master(pdev);

        /* Unmap BAR2 I/O resource */
        if (adapter->io_addr)
            pci_iounmap(pdev, adapter->io_addr);

        /* Unmap BAR0 MMIO resource */
        if (adapter->hw_addr)
            pci_iounmap(pdev, adapter->hw_addr);

        kfree(adapter);
        pci_set_drvdata(pdev, NULL);
    }

    pci_release_regions(pdev);
    pci_disable_device(pdev);
}

static struct pci_driver e1000_driver = {
    .name     = "my_e1000",
    .id_table = e1000_id_table,
    .probe    = e1000_probe,
    .remove   = e1000_remove,
};

module_pci_driver(e1000_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Advanced OS");
MODULE_DESCRIPTION("Educational Intel 82540EM PCI driver");
