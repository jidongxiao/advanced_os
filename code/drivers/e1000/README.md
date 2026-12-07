# Educational e1000 PCI Driver

This project develops a simple Linux PCI network driver for the Intel 82540EM Gigabit Ethernet Controller (`8086:100e`).

The driver is developed incrementally. Each milestone introduces new functionality and is saved as a Git commit and tag so that earlier implementations can be revisited.

## Development Milestones

| Step | Milestone | Description |
|---|---|---|
| 1 | PCI Driver Skeleton | Register a PCI driver, detect the 82540EM, and implement `probe()` and `remove()`. |
| 2 | PCI Resource Management | Enable the PCI device and request its hardware resources. |
| 3 | MMIO Mapping | Map the NIC's memory-mapped registers. |
| 4 | Register Access | Read and write e1000 hardware registers. |
| 5 | Hardware Initialization | Reset and initialize the NIC. |
| 6 | Packet Transmission | Implement TX descriptor rings and packet transmission. |
| 7 | Packet Reception | Implement RX descriptor rings and packet reception. |
| 8 | Interrupt Handling | Register and handle NIC interrupts. |
| 9 | Network Interface | Register a Linux `net_device` and integrate with the networking stack. |

## Git Milestones

Each completed step should be committed and tagged.

Example:

```bash
git add code/drivers/e1000/
git commit -m "Add e1000 PCI driver skeleton (Step 1)"
git tag e1000-step1
```

For subsequent milestones, use corresponding commit messages and tags:

- `e1000-step2`
- `e1000-step3`
- `e1000-step4`
- And so on.

To inspect a previous version:

```bash
git show e1000-step1:code/drivers/e1000/e1000_main.c
```

To restore the directory to a previous milestone:

```bash
git restore --source=e1000-step1 -- code/drivers/e1000/
```

## Test Environment

The driver is developed and tested in a Linux virtual machine with two Intel 82540EM virtual network adapters:

| PCI Address | Purpose |
|---|---|
| `0000:00:03.0` | Management NIC; used for SSH connectivity. |
| `0000:00:08.0` | Experimental NIC; used for testing `my_e1000`. |

**Important:** Only bind `my_e1000` to the experimental NIC (`0000:00:08.0`). Do not disturb the management NIC.

## References

- Linux kernel source: `drivers/net/ethernet/intel/e1000/`
- Intel 82540EM Gigabit Ethernet Controller documentation
