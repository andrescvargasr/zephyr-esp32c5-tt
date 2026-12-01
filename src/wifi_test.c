/*
 * Copyright (c) 2016 Intel Corporation.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * TODO:
 * - [] Add blinking error when device is not connect to the Wi-Fi.
 * - [] Add IDs commands
 * - [x] Add GPIO
 * - [x] Add ADC
 * FIXME:
 * - [] main thread is overflow memory. Check what is happening.
 * - [x] ADC -ETIMEDOUT error
 */

#include <zephyr/kernel.h>
#include <errno.h>

#include <stdio.h>
#include <zephyr/drivers/gpio.h>

// From MQTT publisher sample
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(net_mqtt_publisher_sample, LOG_LEVEL_DBG);

#include <zephyr/posix/poll.h>
#include <zephyr/posix/arpa/inet.h>

#include <zephyr/net/socket.h>
#include <zephyr/net/mqtt.h>
#include <zephyr/random/random.h>
#if defined(CONFIG_LOG_BACKEND_MQTT)
#include <zephyr/logging/log_backend_mqtt.h>
#endif

#include <string.h>

#include "config.h"
#include "net_common.h"

// Obtain IP
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/net/wifi_credentials.h>

#include "mqtt_client.h"

// Version control
#include <zephyr/app_version.h>

// Register new shell commands
#include <zephyr/shell/shell.h>

// Adding default wifi credentials for autoconnect
#include <zephyr/net/wifi_credentials.h>

// ADC drivers
#include <zephyr/drivers/led.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <stddef.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/sys/util.h>

const char *ssid = CONFIG_WIFI_SSID;
const char *password = CONFIG_WIFI_PASSWORD;
enum wifi_security_type type = WIFI_SECURITY_TYPE_PSK;

#ifdef CONFIG_BOARD_TECHSTIM
/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS 1000
/* The devicetree node identifier for the "led0" alias. */
#define LED0_NODE DT_ALIAS(led0)
#define HV0_NODE DT_ALIAS(hv0)
#define HV1_NODE DT_ALIAS(hv1)
#define HV2_NODE DT_ALIAS(hv2)
#define HV3_NODE DT_ALIAS(hv3)

#define RUN_EN_NODE DT_ALIAS(run_en)

extern uint8_t payload_parameters_buf[CONFIG_TECHSTIM_DEV_DESC_PAYLOAD_SIZE];

extern bool mqtt_connected;

/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec hv0 = GPIO_DT_SPEC_GET(HV0_NODE, gpios);
static const struct gpio_dt_spec hv1 = GPIO_DT_SPEC_GET(HV1_NODE, gpios);
static const struct gpio_dt_spec hv2 = GPIO_DT_SPEC_GET(HV2_NODE, gpios);
static const struct gpio_dt_spec hv3 = GPIO_DT_SPEC_GET(HV3_NODE, gpios);

static const struct gpio_dt_spec run_en = GPIO_DT_SPEC_GET(RUN_EN_NODE, gpios);

#endif

#if DT_NODE_HAS_STATUS_OKAY(DT_PARENT(LED0_NODE))
static const struct led_dt_spec led0 = LED_DT_SPEC_GET(LED0_NODE);
#else
static const struct led_dt_spec led0;
#endif

// ADC
#if !DT_NODE_EXISTS(DT_PATH(zephyr_user)) || \
	!DT_NODE_HAS_PROP(DT_PATH(zephyr_user), io_channels)
#error "No suitable devicetree overlay specified"
#endif

#define DT_SPEC_AND_COMMA_FOR_INPUTS(node_id, prop, idx)           \
	COND_CODE_1(DT_PHA_HAS_CELL_AT_IDX(node_id, prop, idx, input), \
				(ADC_DT_SPEC_GET_BY_IDX(node_id, idx), ), ())

/* Data of ADC io-channels specified in devicetree. */
static const struct adc_dt_spec adc_channels[] = {
	DT_FOREACH_PROP_ELEM(DT_PATH(zephyr_user), io_channels,
						 DT_SPEC_AND_COMMA_FOR_INPUTS)};

static char server_addr[INET_ADDRSTRLEN] = SERVER_ADDR;

/* The mqtt client struct */
struct mqtt_client client_ctx;

// ADC drivers
uint32_t buf = 0;
struct adc_sequence sequence = {
	.buffer = &buf,
	/* buffer size in bytes, not number of samples */
	.buffer_size = sizeof(buf),
};

// Shell command function
static int cmd_version(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	shell_print(sh, "Showing parameters values:");
	shell_print(sh, "parameters: %s", payload_parameters_buf);
	shell_print(sh, "TechStim App version %d.%d.%d", APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_PATCHLEVEL);

	return 0;
}

SHELL_CMD_ARG_REGISTER(s, NULL, "Show parameters", cmd_version, 1, 0);

#define WIFI_MGMT_EVENTS (NET_EVENT_WIFI_CONNECT_RESULT | NET_EVENT_WIFI_DISCONNECT_RESULT)

static struct net_mgmt_event_callback wifi_mgmt_cb;

static void wifi_mgmt_event_handler(struct net_mgmt_event_callback *cb,
									uint64_t mgmt_event, struct net_if *iface)
{
	const struct wifi_status *status = (const struct wifi_status *)cb->info;

	ARG_UNUSED(iface);

	switch (mgmt_event)
	{
	case NET_EVENT_WIFI_CONNECT_RESULT:
		if (status->status)
		{
			LOG_ERR("Wi-Fi connection failed (%d), reason: %u, status: %u",
					status->status, status->reason_code, status->status_code);
		}
		else
		{
			LOG_INF("Wi-Fi connected successfully");
		}
		break;
	case NET_EVENT_WIFI_DISCONNECT_RESULT:
		LOG_INF("Wi-Fi disconnected (status: %d)", status->status);
		break;
	default:
		break;
	}
}

static int wifi_autoconnect_from_nvs(void)
{
	struct net_if *iface = net_if_get_wifi_sta();
	int ret;

	if (iface == NULL)
	{
		iface = net_if_get_default();
	}

	if (iface == NULL)
	{
		LOG_ERR("No default or Wi-Fi STA network interface");
		return -ENODEV;
	}

	if (wifi_credentials_is_empty())
	{
		LOG_WRN("No Wi-Fi credentials save in NVS");
		return -ENOENT;
	}

#ifdef CONFIG_WIFI_CREDENTIALS_CONNECT_STORED
	ret = net_mgmt(NET_REQUEST_WIFI_CONNECT_STORED, iface, NULL, 0);
	if (ret)
	{
		LOG_ERR("Auto-connect request failed: %d", ret);
		return ret;
	}

	LOG_INF("Auto-connect requested using saved Wi-Fi credentials");
	return 0;
#else
	LOG_ERR("CONFIG_WIFI_CREDENTIALS_CONNECT_STORED is not enabled");
	return -ENOTSUP;
#endif
}

// static int wait_for_network(void)
// {
// 	struct net_if *iface = net_if_get_wifi_sta();

// 	if (iface == NULL) {
// 		LOG_ERR("No Wi-Fi STA network interface");
// 		return -ENODEV;
// 	}

// 	int64_t deadline = k_uptime_get() + 30000;

// 	while (k_uptime_get() < deadline) {
// 		if (net_if_ipv4_get_global_addr(iface, NET_ADDR_PREFERRED) != NULL) {
// 			LOG_INF("Wi-Fi network address is ready");
// 			return 0;
// 		}

// 		k_msleep(100);
// 	}

// 	LOG_ERR("Timed out waiting for a Wi-Fi network address");
// 	return -ETIMEDOUT;
// }

// Adding a callback function to the button
static void button_input_cb(struct input_event *evt, void *user_data)
{
	int ret;
	static bool led_state = true;
	static int count = 0;
	static uint8_t state = 0;

	if (evt->sync == 0)
	{
		return;
	}

	printk("Button %d %s at %" PRIu32 "\n",
		   evt->code,
		   evt->value ? "pressed" : "released",
		   k_cycle_get_32());

	if (led0.dev != NULL)
	{
		led_set_brightness_dt(&led0, evt->value ? 100 : 0);
	}

	count += evt->value;

	ret = gpio_pin_toggle_dt(&led);
	if (ret < 0)
	{
		return;
	}

	if (evt->value != 0)
	{
		if (count % 2 == 0)
		{
			ret = state == 0 ? gpio_pin_set_dt(&hv0, 1) : gpio_pin_set_dt(&hv0, 0);
			if (ret < 0)
			{
				return;
			}
			ret = state == 1 ? gpio_pin_set_dt(&hv1, 1) : gpio_pin_set_dt(&hv1, 0);
			if (ret < 0)
			{
				return;
			}
			ret = state == 2 ? gpio_pin_set_dt(&hv2, 1) : gpio_pin_set_dt(&hv2, 0);
			if (ret < 0)
			{
				return;
			}
			ret = state == 3 ? gpio_pin_set_dt(&hv3, 1) : gpio_pin_set_dt(&hv3, 0);
			if (ret < 0)
			{
				return;
			}

			ret = gpio_pin_set_dt(&run_en, 1);
			if (ret < 0)
			{
				return;
			}
			printf("HV Outputs states: ON\n");
			printf("RUN_EN states: ON\n");
			printf("State: %d\n", state);

			if (state == 3)
			{
				state = 0;
			}
			else
			{
				state++;
			}
		}
		else
		{
			ret = gpio_pin_set_dt(&hv0, 0);
			if (ret < 0)
			{
				return;
			}
			ret = gpio_pin_set_dt(&hv1, 0);
			if (ret < 0)
			{
				return;
			}
			ret = gpio_pin_set_dt(&hv2, 0);
			if (ret < 0)
			{
				return;
			}
			ret = gpio_pin_set_dt(&hv3, 0);
			if (ret < 0)
			{
				return;
			}

			ret = gpio_pin_set_dt(&run_en, 0);
			if (ret < 0)
			{
				return;
			}

			printf("HV Outputs states: OFF\n");
			printf("RUN_EN states: OFF\n");
			// printf("RUN_RD state: %d\n", gpio_pin_get_dt(&run_rd));
		}
	}

	// ADC
	printk("ADC reading[%u]:\n", count++);
	for (size_t i = 0U; i < ARRAY_SIZE(adc_channels); i++)
	{
		int32_t val_mv;

		/*
		 * Clear buffer before reading.  This ensures the upper 16-bits will be zero
		 * when the adc uses a 16-bit buffer size.
		 */
		buf = 0;

		printk("- %s, channel %d: ",
			   adc_channels[i].dev->name,
			   adc_channels[i].channel_id);

		(void)adc_sequence_init_dt(&adc_channels[i], &sequence);

		// Add a do-while loop to a-ETIMEDOUT error when Wi-Fi modem-sleep window made the ADC sampling fail
		do
		{
			ret = adc_read_dt(&adc_channels[i], &sequence);
		} while (ret == -ETIMEDOUT);

		if (ret < 0)
		{
			printk("Could not read (%d)\n", ret);
			continue;
		}

		/*
		 * If using differential mode, the 16 bit value
		 * in the ADC sample buffer should be a signed 2's
		 * complement value.
		 */
		if (adc_channels[i].channel_cfg.differential)
		{
			val_mv = (int32_t)((int16_t)buf);
		}
		else
		{
			val_mv = (int32_t)buf;
		}
		printk("%" PRId32, val_mv);
		ret = adc_raw_to_millivolts_dt(&adc_channels[i],
									   &val_mv);
		/* conversion to mV may not be supported, skip if not */
		if (ret < 0)
		{
			printk(" (value in mV not available)\n");
		}
		else
		{
			printk(" = %" PRId32 " mV\n", val_mv);
		}
	}

	led_state = !led_state;
	printf("LED state: %s\n", led_state ? "ON" : "OFF");
}

INPUT_CALLBACK_DEFINE(NULL, button_input_cb, NULL);

int main(void)
{
	int ret;

	LOG_INF("TechStim App version: %d.%d.%d", APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_PATCHLEVEL);

#ifdef CONFIG_BOARD_TECHSTIM
	LOG_INF("Starting Wi-Fi test with LED indication");
	bool led_state = false;

	if (!gpio_is_ready_dt(&led))
	{
		return 0;
	}

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0)
	{
		return 0;
	}

	ret = gpio_pin_set_dt(&led, led_state);
	if (ret < 0)
	{
		return 0;
	}

	LOG_INF("LED state: %s", led_state ? "ON" : "OFF");
#else
	LOG_INF("Starting Wi-Fi test without LED indication");
#endif

	// ADC, HV_OUT[3..0] and EN configuration
	if (!gpio_is_ready_dt(&hv0))
	{
		return 0;
	}
	if (!gpio_is_ready_dt(&hv1))
	{
		return 0;
	}
	if (!gpio_is_ready_dt(&hv2))
	{
		return 0;
	}
	if (!gpio_is_ready_dt(&hv3))
	{
		return 0;
	}

	if (!gpio_is_ready_dt(&run_en))
	{
		return 0;
	}

	ret = gpio_pin_configure_dt(&hv0, GPIO_OUTPUT_INACTIVE);
	if (ret < 0)
	{
		return 0;
	}
	ret = gpio_pin_configure_dt(&hv1, GPIO_OUTPUT_INACTIVE);
	if (ret < 0)
	{
		return 0;
	}
	ret = gpio_pin_configure_dt(&hv2, GPIO_OUTPUT_INACTIVE);
	if (ret < 0)
	{
		return 0;
	}
	ret = gpio_pin_configure_dt(&hv3, GPIO_OUTPUT_INACTIVE);
	if (ret < 0)
	{
		return 0;
	}

	ret = gpio_pin_configure_dt(&run_en, GPIO_OUTPUT_INACTIVE);
	if (ret != 0)
	{
		printk("Error al poner el pin logic '0': %d\n", ret);
	};

	/* Configure channels individually prior to sampling. */
	for (size_t i = 0U; i < ARRAY_SIZE(adc_channels); i++)
	{
		if (!adc_is_ready_dt(&adc_channels[i]))
		{
			printk("ADC controller device %s not ready\n", adc_channels[i].dev->name);
			return 0;
		}

		ret = adc_channel_setup_dt(&adc_channels[i]);
		if (ret < 0)
		{
			printk("Could not setup channel #%d (%d)\n", i, ret);
			return 0;
		}
	}

	/* Register Wi-Fi management event callback to monitor connection results */
	net_mgmt_init_event_callback(&wifi_mgmt_cb, wifi_mgmt_event_handler, WIFI_MGMT_EVENTS);
	net_mgmt_add_event_callback(&wifi_mgmt_cb);

	// Test Wifi autoconnect using credentials function to load credentials from Kconfig file
	// and connect to Wi-Fi network. This is optional, as credentials can also be loaded from NVS.
	ret = wifi_credentials_set_personal(
		ssid, strlen(ssid),
		type,
		NULL, 0, // BSSID (NULL if not fixed)
		password, strlen(password),
		0, // flags
		0, // channel (0 for any)
		0  // timeout (0 for default)
	);

	if (ret == 0)
	{
		// Success
		LOG_INF("Wi-Fi credentials set successfully for Kconfig: %s", ssid);
	}
	else
	{
		// Failure
		LOG_ERR("Failed to set Wi-Fi credentials for Kconfig: %s, error code: %d", ssid, ret);
	}

	ret = wifi_autoconnect_from_nvs();
	if (ret < 0)
	{
		LOG_WRN("Wi-Fi autoconnect skipped (%d)", ret);
	}

	wait_for_network();

	struct net_if *iface = net_if_get_wifi_sta();
	if (!iface)
	{
		LOG_INF("No default network interface");
	}
	else
	{
		struct net_if_ipv4 *ipv4 = iface->config.ip.ipv4;
		char buf[NET_IPV6_ADDR_LEN];

		struct in_addr *addr = &ipv4->unicast[0].ipv4.address.net_in_addr;
		// Conversión segura a string
		// sys_le32_to_cpu((net_in_addr)addr.s_addr); // Opcional si ya es host-endian
		net_addr_ntop(AF_INET, &(addr->s_addr), buf, sizeof(buf));

		// Impresión del resultado
		LOG_INF("Dirección IP: %s", buf);

		if (strcmp(server_addr, NO_SERVER_ADDR) == 0)
		{
			LOG_WRN("SERVER_ADDR is empty, assigning new value");
			char new_server_addr[INET_ADDRSTRLEN] = DEFAULT_SERVER_ADDR;
			strncpy(server_addr, new_server_addr, sizeof(new_server_addr));
			LOG_INF("Broker address: %s", server_addr);
		}
		else
		{
			LOG_INF("Broker address: %s", server_addr);
		}

		app_mqtt_init(&client_ctx, server_addr);
		// int rc = app_mqtt_init(&client_ctx, server_addr);
		// if (rc != 0)
		// {
		// 	LOG_ERR("MQTT Init failed [%d]", rc);
		// 	return rc;
		// }

		/* Thread main loop */
		while (1)
		{

#ifdef CONFIG_BOARD_TECHSTIM
			ret = gpio_pin_toggle_dt(&led);
			if (ret < 0)
			{
				return 0;
			}

			led_state = !led_state;
			LOG_INF("LED state: %s", led_state ? "ON" : "OFF");
#endif

			/* Block until MQTT connection is up */
			app_mqtt_connect(&client_ctx);

			/* Handle MQTT inputs and connection */
			app_mqtt_run(&client_ctx);
			k_msleep(SLEEP_TIME_MS);
		}
	}

	LOG_INF("Connected to Wi-Fi");

	// exit(start_app());

	return 0;
}
