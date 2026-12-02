# Lab 6 - PCI Devices — Hardware Resource Inspection

## Overview

In this lab, you will investigate the PCI devices available in your course virtual machine. You will configure the VM with two network interface cards (NICs) and examine their PCI addresses, device identifiers, kernel drivers, hardware resources, and interrupt assignments.

Your goal is to collect information about both NICs and answer the questions in the Specification section. Your answers must be based on your own VM, supported by text responses and screenshots of your observations.

## Assumption

This lab assumes that you are using the course Linux virtual machine.

Your VM must have **two network interface cards (NICs)** configured. The two NICs do not have to be the same model or type. You may use any two NICs supported by your virtualization environment.

Both NICs must be visible to the Linux guest as PCI devices.

## Specification

Investigate the two NICs configured in your VM and answer the following questions:

1. What are the PCI bus addresses of your two Ethernet controllers?

2. Do your two Ethernet controllers have the same Vendor ID, Device ID, and Revision ID? Record the values and identify any differences you find.

3. What kernel driver is currently managing each Ethernet controller? Are both devices using the same driver?

4. What are the starting addresses and sizes of the memory-mapped and I/O-port resources assigned to your experimental Ethernet controller?

5. Which interrupt line is associated with your experimental Ethernet controller?

Your answers must include the actual values observed in your own VM.

## Submission

Submit the following files on Submitty:

1. **One Markdown (`.md`) or plain text (`.txt`) file** containing your answers to all five questions.
2. **One or more screenshots** from your own VM providing evidence to support your answers.

For each question, provide a clear text answer with the actual values you observed. Include screenshots showing the relevant command output and device information. Make sure all screenshots are readable and clearly support your answers.

Your submission must provide sufficient evidence to verify that you performed the investigation in your own VM.

---

**Due Date:** December 10, 2026, at 11:59 PM.
**Grading:** Each lab is worth a maximum of 5 points. Late submissions will be accepted within 3 days after the deadline, with a 1-point penalty applied to the earned grade.
