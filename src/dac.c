/**
 * @file dac.c
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.1
 * @date 2025-07-10
 *
 *
 * TODO:
 * [x] Call i2c from other thread to set DAC output value
 * [] HW considers 2 DAC output and 2 COMP outputs. Write the code for COMP opt.
 * [X] Implement NVS reading to load amplitude for one channel.
 * [x] Implement NVS reading to load amplitude for all channels.
 * [x] Check if FLAG_STIMULATION is enable before set DAC
 * FIXME:
 * [x] Set amplitude for each channel
 */

#include "params.h"
#include "funcs.h" // parameters_get()

#ifdef CONFIG_DAC63204
#define DAC63204 /* Define DAC part number */
#include "params_dac.h"
#endif

#ifndef LOG_EN_DAC_LEVEL
#define LOG_EN_DAC_LEVEL LOG_EN_LEVEL
#endif

#if LOG_EN_DAC_LEVEL == 4
LOG_MODULE_REGISTER(dac_module, LOG_LEVEL_DBG);
#elif LOG_EN_DAC_LEVEL == 3
LOG_MODULE_REGISTER(dac_module, LOG_LEVEL_INF);
#elif LOG_EN_DAC_LEVEL == 2
LOG_MODULE_REGISTER(dac_module, LOG_LEVEL_WRN);
#elif LOG_EN_DAC_LEVEL == 1
LOG_MODULE_REGISTER(dac_module, LOG_LEVEL_ERR);
#endif

// Read non-store in memory or NVS parameters (see func.c and thd_nvs.c)
extern data_nvs_t parameters_nvs_rd;

// I2C_NODE is the devicetree node identifier for the node with alias "DAC63204".
#define I2C1_NODE DT_NODELABEL(dac63204)
static const struct i2c_dt_spec dev_i2c = I2C_DT_SPEC_GET(I2C1_NODE);

// Send/Recv data for I2C communication (DAC)
uint8_t i2c_pkt_send[2];
uint8_t i2c_pkt_recv[2];

/**
 * @brief Check the correct availability of I2C device.
 *
 * @return true If successful.
 * @return false If error.
 */
bool dac_bus_set(void)
{
    if (!device_is_ready(dev_i2c.bus))
    {
        LOG_ERR("I2C bus %s is not ready!", dev_i2c.bus->name);
        return false;
    }

    return true;
}

/**
 * @brief Read multiple bytes from an internal address of an I2C device.
 *
 * This routine reads multiple bytes from an internal address of an
 * I2C device synchronously.
 *
 * @param start_addr The `start_addr` parameter in the `dac_read` function is
 * of type `uint8_t`, which is an unsigned 8-bit integer. It represents the
 * starting address from which data will be read using I2C communication.
 * @param name_register The `name_register` parameter in the `dac_read`
 * function is a pointer to a constant uint8_t. This parameter is used in the
 * `LOG_HEXDUMP_INF` macro to print a hexadecimal dump of the data received
 * over I2C.
 *
 * @retval 0 if the I2C read operation was successful.
 * @retval -1 if there was an error during the read operation.
 */
int dac_read(const uint8_t start_addr, const uint8_t *name_register)
{
    int err = 0;

    err = i2c_write_read_dt(&dev_i2c, &start_addr, 1, i2c_pkt_recv, sizeof(i2c_pkt_recv));

    if (err != 0)
    {
        LOG_ERR("Could not read ADDR %i with I2C (err %i)", start_addr, err);
        // return -1;
        err = -1;
    }

    LOG_HEXDUMP_INF(i2c_pkt_recv, sizeof(i2c_pkt_recv), name_register);

    return err;
}

uint16_t dac_check_register(const uint8_t start_addr, const uint8_t *name_register)
{
    int err = 0;
    uint16_t read_vals = 0;

    err = i2c_write_read_dt(&dev_i2c, &start_addr, 1, i2c_pkt_recv, sizeof(i2c_pkt_recv));

    if (err != 0)
    {
        LOG_ERR("Could not read ADDR %i with I2C (err %i)", start_addr, err);
        // return -1;
        err = -1;
    }

    read_vals = ((uint16_t)i2c_pkt_recv[0] << 8) + (uint16_t)i2c_pkt_recv[1];

    // LOG_HEXDUMP_INF(i2c_pkt_recv, sizeof(i2c_pkt_recv), "Recv pkt");
    // LOG_HEXDUMP_INF(&read_vals, sizeof(read_vals), name_register);
    // LOG_INF("read_Vals: %u", read_vals);

    return (read_vals);
}

/**
 * @brief Write multiple bytes to an internal address of an I2C device.
 *
 * This routine writes multiple bytes to an internal address of an
 * I2C device synchronously.
 *
 * @param start_addr Internal address to which the data is being written.
 * @param buf Memory pool from which the data is transferred.
 * @param num_bytes Number of bytes being written.
 * @param name_register Name of the first register to read.
 *
 * @retval 0 If successful.
 * @retval -EIO General input / output error.
 */
int dac_write(const uint8_t start_addr, const uint8_t *name_register)
{
    int err = 0;
    err = i2c_burst_write_dt(&dev_i2c, start_addr, i2c_pkt_send, sizeof(i2c_pkt_send));
    if (err < 0)
    {
        LOG_ERR("Could not write ADDR %i with I2C (err %i)", start_addr, err);
    }
    else
    {
        LOG_HEXDUMP_DBG(i2c_pkt_send, sizeof(i2c_pkt_send), name_register);
    }

    return err;
}

/**
 * @brief Write then read data from an I2C device.
 *
 * This supports the common operation "this is what I want", "now give
 * it to me" transaction pair through a combined write-then-read bus
 * transaction.
 *
 * @param start_addr Address of the I2C device
 * @param write_buf Pointer to the data to be written
 * @param num_write Number of bytes to write
 * @param read_buf Pointer to storage for read data
 * @param num_read Number of bytes to read
 * @param name_register Name of the first register to read.
 *
 * @retval 0 If successful.
 * @retval -EIO General input / output error.
 * @retval -EIO(x2) General input & output error.
 */
int dac_write_and_read(const uint8_t start_addr,
                       const uint8_t *name_register)
{
    int err = 0;

    err = dac_write(start_addr, name_register);

    if (err != 0)
    {
        LOG_ERR("Failed to read register %x", start_addr);
        err = -1;
    }

    err = i2c_write_read_dt(&dev_i2c, &start_addr, 1, i2c_pkt_recv, sizeof(i2c_pkt_recv));

    if (err != 0)
    {
        LOG_ERR("Failed to read register %x", start_addr);
        err = -1;
    }

    LOG_HEXDUMP_INF(i2c_pkt_recv, sizeof(i2c_pkt_recv), name_register);

    return err;
}

/**
 * @brief Converts a 16-bit unsigned integer to an array of two 8-bit unsigned
 * integers based on a position and mask.
 *
 * @param data_array Store the converted 16-bit data in two separate 8-bit
 * @param data Data value to be converted and stored in the `data_array`.
 * @param pos Number of bits to shift the `data` value to the left before
 * extracting the desired bits using the `mask`.
 * @param mask Bitwise mask to the `data` value before storing it in the
 * `data_array`. It helps in extracting specific bits from the `data` value
 * based on the provided mask.
 */
void dac_uint16_to_array8_pkt(uint16_t data, uint8_t pos, uint16_t mask)
{
    // LOG_DBG("Setting: %x", data);
    i2c_pkt_send[0] = (((data << pos) & mask) >> 0x8U);
    // LOG_DBG("Margin High: %02x", data_array[0]);

    i2c_pkt_send[1] = ((data << pos) & (mask & 0x00FF));
    // LOG_DBG("Margin Low: %02x", data_array[1]);
}

/**
 * The function `dac_send` sends a 16-bit data value to a DAC and returns the
 * result of the write operation.
 *
 * @param data The `data` parameter is a 16-bit unsigned integer that is being
 * passed to the `dac_send` function.
 *
 * @return The function `dac_send` is returning the result of calling the
 * `dac_write` function with arguments `DAC_1_DATA` and `"DAC_1_DATA"`.
 */
int dac_send(uint16_t data, uint16_t position, uint16_t mask, const uint8_t addr, const uint8_t *addr_name)
{
    dac_uint16_to_array8_pkt(data, position, mask);

    return dac_write(addr, addr_name);
}

int dac_send_recv(uint16_t data, uint16_t position, uint16_t mask, const uint8_t addr, const uint8_t *addr_name)
{
    dac_uint16_to_array8_pkt(data, position, mask);

    // return dac_write_and_read(addr, addr_name);
    return dac_write_and_read(addr, addr_name);
}