#include <linux/module.h>
#include <linux/pci.h>

/* Intel 82540EM Gigabit Ethernet Controller */
#define E1000_VENDOR_ID 0x8086
#define E1000_DEVICE_ID 0x100e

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
    dev_info(&pdev->dev,
             "e1000_probe() called for device %s\n",
             pci_name(pdev));

    return 0;
}

/* Called when the device is removed or unbound */
static void e1000_remove(struct pci_dev *pdev)
{
    dev_info(&pdev->dev,
             "e1000_remove() called for device %s\n",
             pci_name(pdev));
}

/* PCI driver definition */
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
