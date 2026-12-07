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
git push origin main --tags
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

## Testing the Driver

Run the following commands inside the Linux VM from the `e1000` driver directory.

### 1. Compile the driver

```bash
make
```

### 2. Load the kernel module

```bash
sudo insmod e1000_main.ko
```

### 3. Bind the experimental NIC to our driver

Set the driver override:

```bash
echo my_e1000 | sudo tee \
  /sys/bus/pci/devices/0000:00:08.0/driver_override
```

Unbind the NIC from the original `e1000` driver:

```bash
echo 0000:00:08.0 | sudo tee \
  /sys/bus/pci/drivers/e1000/unbind
```

Bind it to our driver:

```bash
echo 0000:00:08.0 | sudo tee \
  /sys/bus/pci/drivers/my_e1000/bind
```

### 4. Verify the driver binding and kernel messages

Check which driver manages the experimental NIC:

```bash
lspci -k -s 00:08.0
```

Check the driver's messages:

```bash
sudo dmesg | tail -n 15
```

### 5. Unbind the experimental NIC

```bash
echo 0000:00:08.0 | sudo tee \
  /sys/bus/pci/drivers/my_e1000/unbind
```

This invokes the driver's `remove()` callback.

### 6. Restore the original driver

Clear the driver override:

```bash
echo "" | sudo tee \
  /sys/bus/pci/devices/0000:00:08.0/driver_override
```

Bind the NIC back to the original driver:

```bash
echo 0000:00:08.0 | sudo tee \
  /sys/bus/pci/drivers/e1000/bind
```

### 7. Unload our kernel module

```bash
sudo rmmod e1000_main
```

**Important:** Always restore the experimental NIC to the original `e1000` driver before unloading our module. Keep the management NIC (`0000:00:03.0`) untouched.

## References

- Linux kernel source: `drivers/net/ethernet/intel/e1000/`
- Intel 82540EM Gigabit Ethernet Controller documentation
