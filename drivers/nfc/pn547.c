// SPDX-License-Identifier: GPL-2.0-only
/*
 * NXP PN547 NFC controller with the Android /dev/pn547 ABI.
 */

#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/kref.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/pm_wakeup.h>
#include <linux/pn547.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/wait.h>

#define PN547_MAX_BUFFER_SIZE	512

struct pn547_dev {
	struct i2c_client *client;
	struct miscdevice miscdev;
	struct gpio_desc *ven_gpio;
	struct gpio_desc *firmware_gpio;
	struct gpio_desc *irq_gpio;
	struct wakeup_source *wakeup_source;
	struct mutex read_mutex; /* Serializes readers waiting for data. */
	struct mutex power_mutex; /* Serializes power and write operations. */
	wait_queue_head_t read_wq;
	atomic_t irq_pending;
	atomic_t cancel_read;
	atomic_t dead;
	bool irq_enabled;
	bool irq_wake_enabled;
	struct kref refcount;
};

static void pn547_dev_release(struct kref *ref)
{
	struct pn547_dev *pn547 = container_of(ref, struct pn547_dev, refcount);

	kfree(pn547);
}

static irqreturn_t pn547_irq_handler(int irq, void *data)
{
	struct pn547_dev *pn547 = data;

	atomic_set(&pn547->irq_pending, 1);
	__pm_wakeup_event(pn547->wakeup_source, 2000);
	wake_up_interruptible(&pn547->read_wq);

	return IRQ_HANDLED;
}

static ssize_t pn547_read(struct file *file, char __user *buf, size_t count,
			  loff_t *offset)
{
	struct pn547_dev *pn547 = file->private_data;
	u8 tmp[PN547_MAX_BUFFER_SIZE];
	int irq_level, len, ret;

	if (!count)
		return 0;
	len = min_t(size_t, count, sizeof(tmp));

	if (mutex_lock_interruptible(&pn547->read_mutex))
		return -ERESTARTSYS;

	for (;;) {
		if (atomic_read(&pn547->dead)) {
			ret = -ENODEV;
			goto out;
		}
		if (atomic_xchg(&pn547->cancel_read, 0)) {
			ret = -EINTR;
			goto out;
		}

		irq_level = gpiod_get_raw_value(pn547->irq_gpio);
		if (irq_level < 0) {
			ret = irq_level;
			goto out;
		}
		if (atomic_read(&pn547->irq_pending) || irq_level > 0)
			break;

		if (file->f_flags & O_NONBLOCK) {
			ret = -EAGAIN;
			goto out;
		}

		ret = wait_event_interruptible(pn547->read_wq,
					       atomic_read(&pn547->irq_pending) ||
					       atomic_read(&pn547->cancel_read) ||
					       atomic_read(&pn547->dead));
		if (ret)
			goto out;
	}

	atomic_set(&pn547->irq_pending, 0);
	ret = i2c_master_recv(pn547->client, tmp, len);
	if (ret < 0)
		goto out;
	if (ret > len) {
		ret = -EIO;
		goto out;
	}

	irq_level = gpiod_get_raw_value(pn547->irq_gpio);
	if (irq_level < 0) {
		ret = irq_level;
		goto out;
	}
	if (irq_level > 0)
		atomic_set(&pn547->irq_pending, 1);

	if (copy_to_user(buf, tmp, ret))
		ret = -EFAULT;
out:
	mutex_unlock(&pn547->read_mutex);
	return ret;
}

static ssize_t pn547_write(struct file *file, const char __user *buf,
			   size_t count, loff_t *offset)
{
	struct pn547_dev *pn547 = file->private_data;
	u8 tmp[PN547_MAX_BUFFER_SIZE];
	int len, ret, retry;

	if (!count)
		return 0;
	len = min_t(size_t, count, sizeof(tmp));

	if (copy_from_user(tmp, buf, len))
		return -EFAULT;

	if (mutex_lock_interruptible(&pn547->power_mutex))
		return -ERESTARTSYS;
	if (atomic_read(&pn547->dead)) {
		ret = -ENODEV;
		goto out;
	}

	for (retry = 0; retry < 3; retry++) {
		ret = i2c_master_send(pn547->client, tmp, len);
		if (ret == len)
			break;
		if (ret >= 0)
			ret = -EIO;
		if (retry < 2)
			usleep_range(6000, 10000);
	}
out:
	mutex_unlock(&pn547->power_mutex);
	return ret;
}

static int pn547_set_irq_enabled(struct pn547_dev *pn547, bool enable)
{
	int ret;

	if (enable && pn547->irq_enabled)
		return 0;
	if (!enable && !pn547->irq_enabled && !pn547->irq_wake_enabled)
		return 0;

	if (enable) {
		enable_irq(pn547->client->irq);
		if (!pn547->irq_wake_enabled) {
			ret = enable_irq_wake(pn547->client->irq);
			if (ret) {
				disable_irq(pn547->client->irq);
				return ret;
			}
			pn547->irq_wake_enabled = true;
		}
		pn547->irq_enabled = true;
	} else {
		if (pn547->irq_wake_enabled) {
			ret = disable_irq_wake(pn547->client->irq);
			if (!ret)
				pn547->irq_wake_enabled = false;
		} else {
			ret = 0;
		}
		if (pn547->irq_enabled)
			disable_irq(pn547->client->irq);
		pn547->irq_enabled = false;
		return ret;
	}

	return 0;
}

static long pn547_ioctl(struct file *file, unsigned int cmd,
			unsigned long arg)
{
	struct pn547_dev *pn547 = file->private_data;
	int ret = 0;

	if (atomic_read(&pn547->dead))
		return -ENODEV;
	if (cmd != PN547_SET_PWR)
		return -EINVAL;
	if (arg > 3)
		return -EINVAL;
	if (arg == 3) {
		atomic_set(&pn547->cancel_read, 1);
		wake_up_interruptible(&pn547->read_wq);
		return 0;
	}

	if (mutex_lock_interruptible(&pn547->power_mutex))
		return -ERESTARTSYS;
	if (atomic_read(&pn547->dead)) {
		ret = -ENODEV;
		goto out;
	}

	switch (arg) {
	case 0:
		ret = pn547_set_irq_enabled(pn547, false);
		gpiod_set_value_cansleep(pn547->firmware_gpio, 0);
		gpiod_set_value_cansleep(pn547->ven_gpio, 0);
		usleep_range(10000, 10050);
		break;
	case 1:
		gpiod_set_value_cansleep(pn547->firmware_gpio, 0);
		gpiod_set_value_cansleep(pn547->ven_gpio, 1);
		usleep_range(10000, 10050);
		ret = pn547_set_irq_enabled(pn547, true);
		if (ret) {
			gpiod_set_value_cansleep(pn547->ven_gpio, 0);
			gpiod_set_value_cansleep(pn547->firmware_gpio, 0);
		}
		break;
	case 2:
		gpiod_set_value_cansleep(pn547->ven_gpio, 1);
		gpiod_set_value_cansleep(pn547->firmware_gpio, 1);
		usleep_range(10000, 10050);
		gpiod_set_value_cansleep(pn547->ven_gpio, 0);
		usleep_range(10000, 10050);
		gpiod_set_value_cansleep(pn547->ven_gpio, 1);
		usleep_range(10000, 10050);
		ret = pn547_set_irq_enabled(pn547, true);
		if (ret) {
			gpiod_set_value_cansleep(pn547->ven_gpio, 0);
			gpiod_set_value_cansleep(pn547->firmware_gpio, 0);
		}
		break;
	}
out:
	mutex_unlock(&pn547->power_mutex);
	return ret;
}

static int pn547_open(struct inode *inode, struct file *file)
{
	struct miscdevice *miscdev = file->private_data;
	struct pn547_dev *pn547 = container_of(miscdev, struct pn547_dev,
					       miscdev);

	if (!kref_get_unless_zero(&pn547->refcount))
		return -ENODEV;
	if (atomic_read(&pn547->dead)) {
		kref_put(&pn547->refcount, pn547_dev_release);
		return -ENODEV;
	}
	file->private_data = pn547;
	return 0;
}

static int pn547_release(struct inode *inode, struct file *file)
{
	struct pn547_dev *pn547 = file->private_data;

	kref_put(&pn547->refcount, pn547_dev_release);
	return 0;
}

static const struct file_operations pn547_fops = {
	.owner = THIS_MODULE,
	.llseek = no_llseek,
	.open = pn547_open,
	.release = pn547_release,
	.read = pn547_read,
	.write = pn547_write,
	.unlocked_ioctl = pn547_ioctl,
};

static int pn547_probe(struct i2c_client *client)
{
	struct pn547_dev *pn547;
	int ret;

	if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C))
		return -EOPNOTSUPP;
	if (client->irq <= 0)
		return dev_err_probe(&client->dev, -EINVAL,
				     "missing interrupt\n");

	pn547 = kzalloc(sizeof(*pn547), GFP_KERNEL);
	if (!pn547)
		return -ENOMEM;

	kref_init(&pn547->refcount);
	pn547->client = client;
	mutex_init(&pn547->read_mutex);
	mutex_init(&pn547->power_mutex);
	init_waitqueue_head(&pn547->read_wq);
	atomic_set(&pn547->irq_pending, 0);
	atomic_set(&pn547->cancel_read, 0);
	atomic_set(&pn547->dead, 0);

	pn547->ven_gpio = devm_gpiod_get(&client->dev, "ven", GPIOD_OUT_LOW);
	if (IS_ERR(pn547->ven_gpio)) {
		ret = dev_err_probe(&client->dev, PTR_ERR(pn547->ven_gpio),
				    "failed to get VEN GPIO\n");
		goto err_put;
	}
	pn547->firmware_gpio =
		devm_gpiod_get(&client->dev, "firmware", GPIOD_OUT_LOW);
	if (IS_ERR(pn547->firmware_gpio)) {
		ret = dev_err_probe(&client->dev,
				    PTR_ERR(pn547->firmware_gpio),
				    "failed to get firmware GPIO\n");
		goto err_put;
	}
	pn547->irq_gpio = devm_gpiod_get(&client->dev, "irq", GPIOD_IN);
	if (IS_ERR(pn547->irq_gpio)) {
		ret = dev_err_probe(&client->dev, PTR_ERR(pn547->irq_gpio),
				    "failed to get IRQ GPIO\n");
		goto err_put;
	}
	if (gpiod_cansleep(pn547->irq_gpio)) {
		ret = dev_err_probe(&client->dev, -EINVAL,
				    "IRQ GPIO must be non-sleeping\n");
		goto err_put;
	}

	pn547->wakeup_source = wakeup_source_register(&client->dev, "pn547");
	if (!pn547->wakeup_source) {
		ret = -ENOMEM;
		goto err_put;
	}

	pn547->miscdev.minor = MISC_DYNAMIC_MINOR;
	pn547->miscdev.name = "pn547";
	pn547->miscdev.fops = &pn547_fops;
	pn547->miscdev.parent = &client->dev;

	ret = devm_request_irq(&client->dev, client->irq, pn547_irq_handler,
			       IRQF_TRIGGER_RISING, "pn547", pn547);
	if (ret) {
		ret = dev_err_probe(&client->dev, ret, "failed to request IRQ\n");
		goto err_wakeup_source;
	}
	disable_irq(client->irq);

	ret = misc_register(&pn547->miscdev);
	if (ret) {
		ret = dev_err_probe(&client->dev, ret,
				    "failed to register /dev/pn547\n");
		goto err_wakeup_source;
	}

	i2c_set_clientdata(client, pn547);
	return 0;

err_wakeup_source:
	wakeup_source_unregister(pn547->wakeup_source);
err_put:
	kref_put(&pn547->refcount, pn547_dev_release);
	return ret;
}

static int pn547_remove(struct i2c_client *client)
{
	struct pn547_dev *pn547 = i2c_get_clientdata(client);
	int ret;

	misc_deregister(&pn547->miscdev);
	atomic_set(&pn547->dead, 1);
	wake_up_interruptible(&pn547->read_wq);

	mutex_lock(&pn547->read_mutex);
	mutex_unlock(&pn547->read_mutex);
	mutex_lock(&pn547->power_mutex);
	ret = pn547_set_irq_enabled(pn547, false);
	if (ret)
		dev_warn(&client->dev, "failed to disable IRQ wake: %d\n", ret);
	gpiod_set_value_cansleep(pn547->firmware_gpio, 0);
	gpiod_set_value_cansleep(pn547->ven_gpio, 0);
	mutex_unlock(&pn547->power_mutex);

	wakeup_source_unregister(pn547->wakeup_source);
	kref_put(&pn547->refcount, pn547_dev_release);
	return 0;
}

static const struct of_device_id pn547_of_match[] = {
	{ .compatible = "nxp,pn547" },
	{ .compatible = "pn547" },
	{}
};
MODULE_DEVICE_TABLE(of, pn547_of_match);

static const struct i2c_device_id pn547_id[] = {
	{ "pn547" },
	{}
};
MODULE_DEVICE_TABLE(i2c, pn547_id);

static struct i2c_driver pn547_driver = {
	.driver = {
		.name = "pn547",
		.of_match_table = pn547_of_match,
	},
	.probe_new = pn547_probe,
	.remove = pn547_remove,
	.id_table = pn547_id,
};
module_i2c_driver(pn547_driver);

MODULE_DESCRIPTION("NXP PN547 NFC controller character-device driver");
MODULE_LICENSE("GPL");
