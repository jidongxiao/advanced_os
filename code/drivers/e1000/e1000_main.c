#include <linux/module.h>
#include <linux/pci.h>
#include <linux/slab.h>
#include <linux/io.h>

/* Intel 82540EM Gigabit Ethernet Controller */
#define E1000_VENDOR_ID 0x8086
#define E1000_DEVICE_ID 0x100e

/* e1000 register offsets relative to BAR0 */
#define E1000_REG_CTRL    0x0000
#define E1000_REG_STATUS  0x0008
#define E1000_REG_IMC     0x00D8

/* Per-device data */
struct e1000_adapter {
    void __iomem *hw_addr;
};

/* Read a 32-bit e1000 register */
static inline u32 e1000_read_reg(struct e1000_adapter *adapter,
                                 u32 reg)
{
    return readl(adapter->hw_addr + reg);
}

/* Write a 32-bit e1000 register */
static inline void e1000_write_reg(struct e1000_adapter *adapter,
                                   u32 reg,
                                   u32 value)
{
    writel(value, adapter->hw_addr + reg);
}

/*
 * This educational driver supports only the Intel 82540EM.
 *
 * The real Linux e1000 driver supports multiple Intel Ethernet controllers.
 * See drivers/net/ethernet/intel/e1000/e1000_main.c
 * in the Linux kernel source for its complete PCI device ID table.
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

    /* Display the resources assigned to the PCI device */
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
        dev_err(&pdev->dev, "Failed to allocate adapter structure\n");
        err = -ENOMEM;
        goto err_release_regions;
    }

    /* Map BAR0 into the kernel virtual address space */
    adapter->hw_addr = pci_iomap(pdev, 0, 0);
    if (!adapter->hw_addr) {
        dev_err(&pdev->dev, "Failed to map BAR0\n");
        err = -ENOMEM;
        goto err_free_adapter;
    }

    /* Save per-device data */
    pci_set_drvdata(pdev, adapter);

    dev_info(&pdev->dev,
             "BAR0 mapped: virtual address=%p, size=%#llx\n",
             adapter->hw_addr,
             (unsigned long long)bar_size);

    /* Read the CTRL register */
    ctrl = e1000_read_reg(adapter, E1000_REG_CTRL);
    dev_info(&pdev->dev, "CTRL register: 0x%08x\n", ctrl);

    /* Read the STATUS register */
    status = e1000_read_reg(adapter, E1000_REG_STATUS);
    dev_info(&pdev->dev, "STATUS register: 0x%08x\n", status);

    /* Mask all device interrupts */
    e1000_write_reg(adapter, E1000_REG_IMC, 0xFFFFFFFF);
    dev_info(&pdev->dev, "All device interrupts masked\n");

    return 0;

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
        /* Unmap BAR0 */
        if (adapter->hw_addr)
            pci_iounmap(pdev, adapter->hw_addr);

        kfree(adapter);
        pci_set_drvdata(pdev, NULL);
    }

    /* Release PCI resources and disable the device */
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
