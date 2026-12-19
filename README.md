# Lesson 16 extension: Orange Pi 5 Plus blue LED via ioctl

Target: Orange Pi 5 Plus, Orange Pi Jammy, vendor 6.1.99-rockchip-rk3588.
Run commands on the board from this directory. This is a standalone exercise;
the dummy platform driver from lesson 16 is not required. No external wiring.
Source only; not compiled or run on the board by the author of this exercise.

## Build

    uname -r
    sudo apt update
    sudo apt install build-essential device-tree-compiler
    ls -l /lib/modules/$(uname -r)/build/Makefile
    make
    make preflight

If the Makefile is missing, install the matching Orange Pi arm64 kernel headers
for the running kernel first. Look for a matching package with:
    
    ls /opt/linux-headers*deb

Use sudo apt install /opt/EXACT_FILENAME.deb with the actual matching file.
Do not use headers from an x86 PC. This driver uses the Linux 6.1 int remove callback.

Stop if preflight fails. It checks the base DTB and temporarily merges the overlay
without writing to /boot. Check any other enabled overlays for conflicts with the
blue LED or GPIO3_A6. The vendor source used for the wiring is:
https://github.com/orangepi-xunlong/linux-orangepi/blob/orange-pi-6.1-rk35xx/arch/arm64/boot/dts/rockchip/rk3588-orangepi-5-plus.dts

## Enable the overlay

    sudo cp -an /boot/orangepiEnv.txt /boot/orangepiEnv.txt.before-opi5p-led
    sudo install -D -m 0644 opi5p-led.dtbo /boot/overlay-user/opi5p-led.dtbo
    sudo nvim /boot/orangepiEnv.txt

Keep just one user_overlays line. Append opi5p-led to its space-separated list.
If absent, add:

    user_overlays=opi5p-led

Example if lesson 15 is enabled: user_overlays=my_overlay opi5p-led
Keep the other settings, including fdtfile. Do not add the .dtbo suffix.

    sudo reboot

Reconnect and cd back to this directory. Check the live tree:

    tr -d '\0' </proc/device-tree/opi5p-led-ioctl/compatible
    echo
    tr -d '\0' </proc/device-tree/gpio-leds/blue_led@1/status
    echo

Expect tutorial,opi5p-blue-led and disabled. If either differs, check the boot
configuration before proceeding. The green LED stays with gpio-leds.

## Load and use

    sudo insmod ./opi5p_led.ko
    sudo dmesg | tail -30
    ls -l /dev/opi5p-led
    sudo ./ledctl on
    sudo ./ledctl get
    sudo ./ledctl off
    sudo ./ledctl blink 5

Expect get to print on after on. Blink runs in user space, 300 ms per half-cycle.
If interrupted, use off. GET reads the logical GPIO level, not optical brightness.
If insmod succeeds but the node is missing, check the compatible property and
dmesg: registering a driver can succeed even if probe does not run or fails.
A busy GPIO often means another consumer still owns it. Do not force access.
For invalid module format compare uname -r with modinfo -F vermagic ./opi5p_led.ko.

## What to read in the code

1. opi5p-led.dts disables only the original blue child and adds a platform device.
   The parent keeps its existing pinctrl group. The gpio3 specifier has bank-local
   offset 6 and flag 0 (active high).
2. opi5p_led.c: led_matches connects compatible to led_probe. devm_gpiod_get
   resolves "led" to led-gpios and sets the output low. misc_register creates
   a character interface using a dynamic minor. No mknod or class_create needed.
3. led_ioctl.h is shared. LED_SET copies one __u32 from the caller; LED_GET
   copies one back. The type in the macro is the payload, while ioctl takes
   its address. Compare ledctl.c with led_ioctl in the module.
4. The mutex serializes GPIO operations and detach. The reference count keeps
   the context alive across manual unbind until the last open file closes.
   The managed GPIO is released separately by the platform device core.

## Optional: install for later boots

After confirming manual loading works:

    sudo install -D -m 0644 opi5p_led.ko /lib/modules/$(uname -r)/extra/opi5p_led.ko
    sudo depmod -a

The OF module alias allows udev to load the module for the new device.
If needed use sudo modprobe opi5p_led. Rebuild after changing kernels.

## Restore stock behavior

    sudo ./ledctl off
    sudo rmmod opi5p_led

Skip those commands if not loaded. If you used the optional install, also run:

    sudo rm -f /lib/modules/$(uname -r)/extra/opi5p_led.ko
    sudo depmod -a

Edit /boot/orangepiEnv.txt and remove only the opi5p-led token. Delete the
user_overlays line if it is now empty. Then:

    sudo rm -f /boot/overlay-user/opi5p-led.dtbo
    sudo reboot

Unloading alone leaves the overlay active. Reboot without it to restore the
stock LED driver. If boot configuration needs recovery, mount the boot media
on another Linux system and undo the edit there or restore the saved backup.
