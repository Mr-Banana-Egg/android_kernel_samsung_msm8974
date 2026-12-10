// SPDX-License-Identifier: GPL-2.0-only
/*
 * Samsung Vienna eDP backlight controller
 */

#include <linux/backlight.h>
#include <linux/fb.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>

struct samsung_edp_backlight {
	struct i2c_client *client;
	struct gpio_desc *enable_gpio;
	bool enabled;
};

struct samsung_edp_backlight_setting {
	u8 reg;
	u8 value;
};

static const struct samsung_edp_backlight_setting vienna_settings[] = {
	{ 0x01, 0x80 },
	{ 0xa0, 0xff },
	{ 0xa1, 0x5f },
	{ 0x98, 0xa1 },
	{ 0x9e, 0x21 },
	{ 0xa2, 0x28 },
	{ 0xa3, 0x5e },
	{ 0xa4, 0x72 },
	{ 0xa5, 0x04 },
	{ 0xa6, 0x40 },
	{ 0xa7, 0xfb },
	{ 0xa8, 0x00 },
	{ 0xa9, 0xa0 },
	{ 0xaa, 0x0f },
	{ 0xab, 0x00 },
	{ 0xac, 0x00 },
	{ 0xad, 0x00 },
	{ 0xae, 0x0e },
	{ 0xaf, 0x01 },
};

static int samsung_edp_backlight_write_settings(
					struct samsung_edp_backlight *bl)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(vienna_settings); i++) {
		int retry, ret = -EIO;

		for (retry = 0; retry < 3; retry++) {
			ret = i2c_smbus_write_i2c_block_data(bl->client,
					vienna_settings[i].reg, 1,
					&vienna_settings[i].value);
			if (!ret)
				break;
		}

		if (ret)
			return ret;
	}

	return 0;
}

static int samsung_edp_backlight_update_status(struct backlight_device *bd)
{
	struct samsung_edp_backlight *bl = bl_get_data(bd);
	int ret;

	if (!backlight_get_brightness(bd)) {
		gpiod_set_value_cansleep(bl->enable_gpio, 0);
		bl->enabled = false;
		return 0;
	}

	if (bl->enabled)
		return 0;

	gpiod_set_value_cansleep(bl->enable_gpio, 1);
	ret = samsung_edp_backlight_write_settings(bl);
	if (ret) {
		dev_err(&bl->client->dev,
			"failed to initialize backlight controller: %d\n", ret);
		gpiod_set_value_cansleep(bl->enable_gpio, 0);
		return ret;
	}

	bl->enabled = true;
	return 0;
}

static const struct backlight_ops samsung_edp_backlight_ops = {
	.options = BL_CORE_SUSPENDRESUME,
	.update_status = samsung_edp_backlight_update_status,
};

static int samsung_edp_backlight_probe(struct i2c_client *client,
				      const struct i2c_device_id *id)
{
	struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.max_brightness = 1,
		.brightness = 1,
		.power = FB_BLANK_POWERDOWN,
	};
	struct samsung_edp_backlight *bl;
	struct backlight_device *bd;

	if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C))
		return -EOPNOTSUPP;

	bl = devm_kzalloc(&client->dev, sizeof(*bl), GFP_KERNEL);
	if (!bl)
		return -ENOMEM;

	bl->client = client;
	bl->enable_gpio = devm_gpiod_get(&client->dev, "enable",
					 GPIOD_OUT_LOW);
	if (IS_ERR(bl->enable_gpio))
		return dev_err_probe(&client->dev, PTR_ERR(bl->enable_gpio),
				     "failed to get enable GPIO\n");

	bd = devm_backlight_device_register(&client->dev, "edp-controller",
					    &client->dev, bl,
					    &samsung_edp_backlight_ops, &props);
	if (IS_ERR(bd))
		return dev_err_probe(&client->dev, PTR_ERR(bd),
				     "failed to register backlight device\n");

	return 0;
}

static const struct of_device_id samsung_edp_backlight_of_match[] = {
	{ .compatible = "samsung,viennalte-edp-backlight" },
	{}
};
MODULE_DEVICE_TABLE(of, samsung_edp_backlight_of_match);

static const struct i2c_device_id samsung_edp_backlight_id[] = {
	{ "vienna-edp-bl", 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, samsung_edp_backlight_id);

static struct i2c_driver samsung_edp_backlight_driver = {
	.driver = {
		.name = "samsung-edp-backlight",
		.of_match_table = samsung_edp_backlight_of_match,
	},
	.probe = samsung_edp_backlight_probe,
	.id_table = samsung_edp_backlight_id,
};
module_i2c_driver(samsung_edp_backlight_driver);

MODULE_DESCRIPTION("Samsung Vienna eDP backlight controller");
MODULE_LICENSE("GPL");
