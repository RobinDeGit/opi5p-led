// SPDX-License-Identifier: GPL-2.0
#include <linux/compat.h>
#include <linux/fs.h>
#include <linux/gpio/consumer.h>
#include <linux/kref.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include "led_ioctl.h"

struct board_led {
	struct miscdevice misc;
	struct gpio_desc *gpio;
	struct mutex lock;
	struct kref refs;
};

static void led_free(struct kref *ref)
{
	kfree(container_of(ref, struct board_led, refs));
}

static int led_open(struct inode *inode, struct file *file)
{
	/* misc_open initially puts the miscdevice in private_data. */
	struct board_led *led = container_of(file->private_data,
					   struct board_led, misc);

	kref_get(&led->refs);
	file->private_data = led;
	return nonseekable_open(inode, file);
}

static int led_release(struct inode *inode, struct file *file)
{
	struct board_led *led = file->private_data;

	kref_put(&led->refs, led_free);
	return 0;
}

static long led_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct board_led *led = file->private_data;
	void __user *ptr = (void __user *)arg;
	__u32 value = 0;
	int ret = 0;

	/* Copy user memory outside the GPIO lock. */
	switch (cmd) {
	case LED_SET:
		if (copy_from_user(&value, ptr, sizeof(value)))
			return -EFAULT;
		if (value > 1)
			return -EINVAL;
		break;
	case LED_GET:
		break;
	default:
		return -ENOTTY;
	}

	mutex_lock(&led->lock);
	if (!led->gpio) {
		ret = -ENODEV;
	} else if (cmd == LED_SET) {
		gpiod_set_value_cansleep(led->gpio, value);
	} else {
		ret = gpiod_get_value_cansleep(led->gpio);
		if (ret >= 0) {
			value = !!ret;
			ret = 0;
		}
	}
	mutex_unlock(&led->lock);

	if (!ret && cmd == LED_GET && copy_to_user(ptr, &value, sizeof(value)))
		return -EFAULT;
	return ret;
}

static const struct file_operations led_fops = {
	.owner = THIS_MODULE,
	.open = led_open,
	.release = led_release,
	.unlocked_ioctl = led_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = compat_ptr_ioctl,
#endif
	.llseek = no_llseek,
};

static int led_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct board_led *led;
	int ret;

	if (!of_machine_is_compatible("rockchip,rk3588-orangepi-5-plus"))
		return -ENODEV;

	/* The file context can outlive a manual platform driver unbind. */
	led = kzalloc(sizeof(*led), GFP_KERNEL);
	if (!led)
		return -ENOMEM;
	kref_init(&led->refs);
	mutex_init(&led->lock);

	/* "led" selects led-gpios in the device tree. */
	led->gpio = devm_gpiod_get(dev, "led", GPIOD_OUT_LOW);
	if (IS_ERR(led->gpio)) {
		ret = dev_err_probe(dev, PTR_ERR(led->gpio), "cannot claim blue LED\n");
		goto put_led;
	}

	led->misc.minor = MISC_DYNAMIC_MINOR;
	led->misc.name = "opi5p-led";
	led->misc.fops = &led_fops;
	led->misc.parent = dev;
	led->misc.mode = 0600;
	ret = misc_register(&led->misc);
	if (ret) {
		dev_err(dev, "misc_register failed: %d\n", ret);
		goto put_led;
	}
	platform_set_drvdata(pdev, led);
	dev_info(dev, "blue LED ready at /dev/opi5p-led\n");
	return 0;

put_led:
	kref_put(&led->refs, led_free);
	return ret;
}

/* Linux 6.1 platform_driver.remove returns int. */
static int led_remove(struct platform_device *pdev)
{
	struct board_led *led = platform_get_drvdata(pdev);

	misc_deregister(&led->misc);
	mutex_lock(&led->lock);
	gpiod_set_value_cansleep(led->gpio, 0);
	led->gpio = NULL;
	mutex_unlock(&led->lock);
	kref_put(&led->refs, led_free);
	return 0;
}

static const struct of_device_id led_matches[] = {
	{ .compatible = "tutorial,opi5p-blue-led" },
	{ }
};
MODULE_DEVICE_TABLE(of, led_matches);

static struct platform_driver led_driver = {
	.probe = led_probe,
	.remove = led_remove,
	.driver = {
		.name = "opi5p_led",
		.of_match_table = led_matches,
	},
};
module_platform_driver(led_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Orange Pi 5 Plus blue LED ioctl exercise");
