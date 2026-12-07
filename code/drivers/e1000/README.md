# Educational e1000 PCI Driver

This project develops an educational Linux PCI driver for the Intel 82540EM Gigabit Ethernet Controller (`8086:100e`).

The purpose of this project is to demonstrate the fundamental concepts involved in writing a Linux device driver. It is not intended to be a fully functional network driver.

Development is organized into incremental Git milestones. Each milestone is saved as a Git tag so that its source code can be revisited and demonstrated independently during lectures.

## 1. Implemented Functionality

The current driver demonstrates the following concepts:

- PCI device identification and matching.
- PCI driver registration and the `probe()` and `remove()` callbacks.
- PCI device enablement and resource reservation.
- PCI BAR inspection and resource reporting.
- BAR0 memory-mapped I/O (MMIO) mapping.
- Hardware register access using `readl()` and `writel()`.
- Interrupt masking.
- Hardware reset, including the 82540EM-specific I/O-mapped register access.
- DMA address mask configuration.
- Transmit (TX) descriptor ring initialization.
- PHY register access through the e1000 MDIC mechanism.
- Reading and interpreting PHY identification and status registers.

### What the driver does not implement

The following functionality is outside the scope of this educational example:

- PHY initialization and auto-negotiation.
- Actual packet transmission.
- Packet reception and RX descriptor rings.
- Interrupt registration and interrupt handling.
- Linux `net_device` registration.
- Integration with the Linux networking stack.

The TX descriptor ring initialization code is implemented, but the current PHY-access version does not invoke it during `probe()`. The driver currently demonstrates PCI device management, hardware reset, register access, and PHY register communication. The original Linux `e1000` driver remains responsible for normal network connectivity.

## 2. Source Code Organization

```text
e1000/
├── Makefile
├── README.md
├── e1000_pci.c
├── e1000_hw.c
├── e1000_hw.h
├── e1000_tx.c
└── e1000_tx.h
```

| File | Responsibility |
|---|---|
| `e1000_pci.c` | PCI driver registration, device matching, `probe()`, and `remove()`. |
| `e1000_hw.c` | Hardware initialization, reset, register access, and PHY communication. |
| `e1000_hw.h` | Hardware-related definitions, structures, and function declarations. |
| `e1000_tx.c` | TX descriptor ring initialization and cleanup. |
| `e1000_tx.h` | TX descriptor and ring definitions. |
| `Makefile` | Builds the component source files into `e1000_main.ko`. |

The Makefile builds a composite kernel module:

```makefile
obj-m += e1000_main.o

e1000_main-y := e1000_pci.o e1000_hw.o e1000_tx.o
```

The module must be compiled against the kernel running inside the Linux VM.

## 3. Git Development Milestones

The following tags represent the development history and can be used to demonstrate the driver incrementally.

| Git tag | Milestone | What to demonstrate |
|---|---|---|
| `e1000-step1` | PCI Driver Skeleton | PCI ID table, driver registration, `probe()`, and `remove()`. |
| `e1000-step2` | PCI Resource Management | Enabling the PCI device and requesting its resources. |
| `e1000-step3` | MMIO Mapping | Inspecting and mapping BAR0. |
| `e1000-step4` | Register Access | Reading and writing e1000 hardware registers. |
| `e1000-step5` | Hardware Reset | Masking interrupts and resetting the NIC. |
| `e1000-refactor` | Source Code Refactoring | Separating PCI, hardware, and TX functionality into different source files. |
| `e1000-step6.1` | TX Descriptor Ring | Allocating and initializing the TX descriptor ring. |
| `e1000-step6.2-phy` | PHY Register Access | Accessing PHY registers through MDIC and reading PHY ID and status. |

These tags are snapshots of the code at each milestone. They allow us to return to an earlier implementation without manually copying or restoring individual source files.

### Inspect a milestone's source code

From the repository root:

```bash
git show e1000-step1:code/drivers/e1000/e1000_pci.c
```

To inspect the files at a particular milestone:

```bash
git ls-tree -r --name-only e1000-step6.2-phy \
  code/drivers/e1000/
```

### Check out a milestone for a lecture demonstration

First, enter the repository in the Linux VM:

```bash
cd ~/advanced_os
```

Fetch the latest tags:

```bash
git fetch --tags
```

Check out the desired milestone. For example:

```bash
git checkout e1000-step3
```

The working directory now contains the source code from that exact milestone.

Build it against the VM's running kernel:

```bash
cd code/drivers/e1000
make clean
make
```

You can then load and test that version of the driver using the instructions below.

Repeat the checkout and build commands for other milestones:

```bash
git checkout e1000-step1
git checkout e1000-step2
git checkout e1000-step3
git checkout e1000-step4
git checkout e1000-step5
git checkout e1000-refactor
git checkout e1000-step6.1
git checkout e1000-step6.2-phy
```

**Important:** Always rebuild the module after switching milestones. Each tag represents a different version of the source code.

### Return to the latest development version

After the lecture demonstration:

```bash
cd ~/advanced_os
git checkout main
git pull
```

Then rebuild the latest version if needed:

```bash
cd code/drivers/e1000
make clean
make
```

Do not switch branches or tags with uncommitted changes that you need to preserve.

## 4. Test Environment

The driver is developed on the host machine and compiled and tested inside a Linux virtual machine.

The VM has two Intel 82540EM virtual network adapters:

| PCI Address | Interface | Purpose |
|---|---|---|
| `0000:00:03.0` | `enp0s3` | Management NIC, used for SSH connectivity. |
| `0000:00:08.0` | `enp0s8` | Experimental NIC, used to test `my_e1000`. |

Both adapters have PCI vendor/device ID `8086:100e`.

**Critical safety rule:** Only bind `my_e1000` to the experimental NIC (`0000:00:08.0`). Never unbind or otherwise disturb the management NIC (`0000:00:03.0`), because doing so may disconnect the SSH session.

## 5. Building and Testing the Driver

Run these commands inside the Linux VM.

### 5.1 Compile the driver

```bash
cd ~/advanced_os/code/drivers/e1000
make clean
make
```

The build produces:

```text
e1000_main.ko
```

### 5.2 Load the kernel module

```bash
sudo insmod e1000_main.ko
```

Check that the module is loaded:

```bash
lsmod | grep e1000_main
```

### 5.3 Bind the experimental NIC to our driver

Set the driver override so that the PCI device can be bound to `my_e1000`:

```bash
echo my_e1000 | sudo tee \
  /sys/bus/pci/devices/0000:00:08.0/driver_override
```

Unbind the experimental NIC from the original Linux `e1000` driver:

```bash
echo 0000:00:08.0 | sudo tee \
  /sys/bus/pci/drivers/e1000/unbind
```

Bind it to our educational driver:

```bash
echo 0000:00:08.0 | sudo tee \
  /sys/bus/pci/drivers/my_e1000/bind
```

### 5.4 Verify the driver binding

```bash
lspci -k -s 00:08.0
```

Alternatively:

```bash
readlink /sys/bus/pci/devices/0000:00:08.0/driver
```

The device should be bound to `my_e1000`.

### 5.5 Examine kernel messages

```bash
sudo dmesg | tail -n 30
```

For the latest PHY-access milestone, the output should include messages indicating:

- Hardware reset completed.
- PHY ID registers were successfully read.
- PHY status registers were successfully read.
- PHY register-access test completed.

The PHY link may report as down because PHY initialization and auto-negotiation are not implemented in this educational driver. This does not mean that PHY register access failed.

## 6. Restore the Original Network Driver

After testing, restore the experimental NIC to the original Linux `e1000` driver.

### 6.1 Unbind our driver

```bash
echo 0000:00:08.0 | sudo tee \
  /sys/bus/pci/drivers/my_e1000/unbind
```

This invokes our driver's `remove()` callback.

### 6.2 Clear the driver override

```bash
echo "" | sudo tee \
  /sys/bus/pci/devices/0000:00:08.0/driver_override
```

### 6.3 Bind the original driver

```bash
echo 0000:00:08.0 | sudo tee \
  /sys/bus/pci/drivers/e1000/bind
```

Verify the binding:

```bash
lspci -k -s 00:08.0
```

The experimental NIC should now be managed by the original `e1000` driver.

### 6.4 Unload our module

```bash
sudo rmmod e1000_main
```

**Important:** Always unbind our driver and restore the original driver before unloading the module. Never disturb the management NIC.

## 7. References

- Linux kernel e1000 driver source: `drivers/net/ethernet/intel/e1000/`
- Intel 82540EM Gigabit Ethernet Controller documentation
- Linux kernel PCI driver API documentation
- Linux kernel DMA API documentation
