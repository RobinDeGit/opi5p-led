/* SPDX-License-Identifier: GPL-2.0 */
#ifndef OPI5P_LED_IOCTL_H
#define OPI5P_LED_IOCTL_H

#include <linux/ioctl.h>
#include <linux/types.h>

/* Both arguments are pointers to a 32-bit logical LED state. */
#define LED_SET _IOW('L', 1, __u32)
#define LED_GET _IOR('L', 2, __u32)

#endif
