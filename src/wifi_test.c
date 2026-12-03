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
#include <zephyr/sys/util.h>

#include "params.h"

const char *ssid = CONFIG_WIFI_SSID;
const char *password = CONFIG_WIFI_PASSWORD;
enum wifi_security_type type = WIFI_SECURITY_TYPE_PSK;

#ifdef CONFIG_BOARD_TECHSTIM
/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS 1000
/* The devicetree node identifier for the "led0" alias. */
#define LED0_NODE DT_ALIAS(led0)

extern uint8_t payload_parameters_buf[CONFIG_TECHSTIM_DEV_DESC_PAYLOAD_SIZE];

extern bool mqtt_connected;

/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

/******************************************************************************/
/*   HIGH VOLTAGE SWITCH DECLARATIONS                                         */
/******************************************************************************/
/* DIN_SW_NODE is the devicetree node identifier for the node with alias "din_sw". */
#define DIN_SW_NODE DT_ALIAS(din_sw)
const struct gpio_dt_spec din_sw = GPIO_DT_SPEC_GET(DIN_SW_NODE, gpios);
/* DIN_SW_NODE is the devicetree node identifier for the node with alias "din_sw". */
#define CLK_SW_NODE DT_ALIAS(clk_sw)
const struct gpio_dt_spec clk_sw = GPIO_DT_SPEC_GET(CLK_SW_NODE, gpios);
/* DIN_SW_NODE is the devicetree node identifier for the node with alias "din_sw". */
#define LE_SW_NODE DT_ALIAS(le_sw)
const struct gpio_dt_spec le_sw = GPIO_DT_SPEC_GET(LE_SW_NODE, gpios);
/* DIN_SW_NODE is the devicetree node identifier for the node with alias "din_sw". */
#define CLR_SW_NODE DT_ALIAS(clr_sw)
const struct gpio_dt_spec clr_sw = GPIO_DT_SPEC_GET(CLR_SW_NODE, gpios);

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

static char server_addr[INET_ADDRSTRLEN] = SERVER_ADDR;

/* The mqtt client struct */
struct mqtt_client client_ctx;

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

	// HIGH VOLTAGE SWITCH
	if (!device_is_ready(din_sw.port))
	{
		LOG_ERR("%s is not ready!", din_sw.port->name);
		return EXIT_FAILURE;
	}
	if (!device_is_ready(clk_sw.port))
	{
		LOG_ERR("%s is not ready!", clk_sw.port->name);
		return EXIT_FAILURE;
	}
	if (!device_is_ready(le_sw.port))
	{
		LOG_ERR("%s is not ready!", le_sw.port->name);
		return EXIT_FAILURE;
	}
	if (!device_is_ready(clr_sw.port))
	{
		LOG_ERR("%s is not ready!", clr_sw.port->name);
		return EXIT_FAILURE;
	}

	// HIGH VOLTAGE SWITCH
	// int ret;
	ret = gpio_pin_configure_dt(&din_sw, GPIO_OUTPUT_INACTIVE);
	if (ret < 0)
	{
		LOG_ERR("%s is not ready: %d", din_sw.port->name, ret);
		return EXIT_FAILURE;
	}
	ret = gpio_pin_configure_dt(&clk_sw, GPIO_OUTPUT_INACTIVE);
	if (ret < 0)
	{
		LOG_ERR("%s is not ready: %d", clk_sw.port->name, ret);
		return EXIT_FAILURE;
	}
	ret = gpio_pin_configure_dt(&le_sw, GPIO_OUTPUT_INACTIVE);
	if (ret < 0)
	{
		LOG_ERR("%s is not ready: %d", le_sw.port->name, ret);
		return EXIT_FAILURE;
	}
	ret = gpio_pin_configure_dt(&clr_sw, GPIO_OUTPUT_INACTIVE);
	if (ret < 0)
	{
		LOG_ERR("%s is not ready: %d", clr_sw.port->name, ret);
		return EXIT_FAILURE;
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
