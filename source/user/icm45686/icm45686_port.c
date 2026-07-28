#include "icm45686_port.h"

#include <stdint.h>
#include <string.h>

#include "inv_imu_driver.h"
#include "ti_msp_dl_config.h"

#define ICM45686_I2C_ADDR (0x69U)
#define ICM45686_UI_I2C   (0U)
#define ICM45686_I2C_TIMEOUT (1000000UL)

static inv_imu_device_t imuDev;

static void icm45686_delay_us(uint32_t us)
{
    delay_cycles((CPUCLK_FREQ / 1000000U) * us);
}

static int wait_i2c_idle(void)
{
    uint32_t timeout = ICM45686_I2C_TIMEOUT;

    while (!(DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_IDLE)) {
        if (timeout-- == 0U) {
            return -1;
        }
    }

    return 0;
}

static int wait_i2c_not_busy(void)
{
    uint32_t timeout = ICM45686_I2C_TIMEOUT;

    while (DL_I2C_getControllerStatus(I2C_1_INST) & DL_I2C_CONTROLLER_STATUS_BUSY_BUS) {
        if (timeout-- == 0U) {
            return -1;
        }
    }

    return 0;
}

static int wait_i2c_rx_data(void)
{
    uint32_t timeout = ICM45686_I2C_TIMEOUT;

    while (DL_I2C_isControllerRXFIFOEmpty(I2C_1_INST)) {
        if (timeout-- == 0U) {
            return -1;
        }
    }

    return 0;
}

static int icm45686_i2c_write(uint8_t reg, const uint8_t *data, uint32_t len)
{
    uint8_t tx[17];

    if ((data == 0) || (len > 16U)) {
        return -1;
    }

    tx[0] = reg;
    for (uint32_t i = 0; i < len; ++i) {
        tx[i + 1U] = data[i];
    }

    DL_I2C_flushControllerTXFIFO(I2C_1_INST);
    DL_I2C_flushControllerRXFIFO(I2C_1_INST);
    DL_I2C_fillControllerTXFIFO(I2C_1_INST, tx, (uint16_t)(len + 1U));

    if (wait_i2c_idle() != 0) {
        return -1;
    }

    DL_I2C_startControllerTransfer(I2C_1_INST, ICM45686_I2C_ADDR,
        DL_I2C_CONTROLLER_DIRECTION_TX, len + 1U);

    if ((wait_i2c_not_busy() != 0) || (wait_i2c_idle() != 0)) {
        return -1;
    }

    DL_I2C_flushControllerTXFIFO(I2C_1_INST);
    return 0;
}

static int icm45686_i2c_read(uint8_t reg, uint8_t *data, uint32_t len)
{
    if ((data == 0) || (len == 0U) || (len > 16U)) {
        return -1;
    }

    DL_I2C_flushControllerTXFIFO(I2C_1_INST);
    DL_I2C_flushControllerRXFIFO(I2C_1_INST);
    DL_I2C_fillControllerTXFIFO(I2C_1_INST, &reg, 1U);

    if (wait_i2c_idle() != 0) {
        return -1;
    }

    DL_I2C_startControllerTransfer(I2C_1_INST, ICM45686_I2C_ADDR,
        DL_I2C_CONTROLLER_DIRECTION_TX, 1U);

    if ((wait_i2c_not_busy() != 0) || (wait_i2c_idle() != 0)) {
        return -1;
    }

    DL_I2C_flushControllerTXFIFO(I2C_1_INST);
    DL_I2C_flushControllerRXFIFO(I2C_1_INST);

    DL_I2C_startControllerTransfer(I2C_1_INST, ICM45686_I2C_ADDR,
        DL_I2C_CONTROLLER_DIRECTION_RX, len);

    for (uint32_t i = 0; i < len; ++i) {
        if (wait_i2c_rx_data() != 0) {
            return -1;
        }
        data[i] = DL_I2C_receiveControllerData(I2C_1_INST);
    }

    if ((wait_i2c_not_busy() != 0) || (wait_i2c_idle() != 0)) {
        return -1;
    }

    return 0;
}

static int icm45686_read_regs(uint8_t reg, uint8_t *buf, uint32_t len)
{
    return icm45686_i2c_read(reg, buf, len);
}

static int icm45686_write_regs(uint8_t reg, const uint8_t *buf, uint32_t len)
{
    for (uint32_t i = 0; i < len; ++i) {
        if (icm45686_i2c_write((uint8_t)(reg + i), &buf[i], 1U) != 0) {
            return -1;
        }
    }

    return 0;
}

int icm45686_setup(int useLn, int accelEnable, int gyroEnable)
{
    int rc = 0;
    uint8_t whoami = 0;
    inv_imu_int_pin_config_t intPinConfig;
    inv_imu_int_state_t intConfig;

    imuDev.transport.read_reg = icm45686_read_regs;
    imuDev.transport.write_reg = icm45686_write_regs;
    imuDev.transport.serif_type = ICM45686_UI_I2C;
    imuDev.transport.sleep_us = icm45686_delay_us;

    icm45686_delay_us(3000U);

    rc |= inv_imu_get_who_am_i(&imuDev, &whoami);
    if ((rc != 0) || (whoami != INV_IMU_WHOAMI)) {
        return -1;
    }

    rc |= inv_imu_soft_reset(&imuDev);
    if (rc != 0) {
        return rc;
    }

    intPinConfig.int_polarity = INTX_CONFIG2_INTX_POLARITY_HIGH;
    intPinConfig.int_mode = INTX_CONFIG2_INTX_MODE_PULSE;
    intPinConfig.int_drive = INTX_CONFIG2_INTX_DRIVE_PP;
    rc |= inv_imu_set_pin_config_int(&imuDev, INV_IMU_INT1, &intPinConfig);

    memset(&intConfig, INV_IMU_DISABLE, sizeof(intConfig));
    intConfig.INV_UI_DRDY = INV_IMU_ENABLE;
    rc |= inv_imu_set_config_int(&imuDev, INV_IMU_INT1, &intConfig);

    rc |= inv_imu_set_accel_fsr(&imuDev, ACCEL_CONFIG0_ACCEL_UI_FS_SEL_4_G);
    rc |= inv_imu_set_gyro_fsr(&imuDev, GYRO_CONFIG0_GYRO_UI_FS_SEL_1000_DPS);
    rc |= inv_imu_set_accel_frequency(&imuDev, ACCEL_CONFIG0_ACCEL_ODR_200_HZ);
    rc |= inv_imu_set_gyro_frequency(&imuDev, GYRO_CONFIG0_GYRO_ODR_200_HZ);
    rc |= inv_imu_set_accel_ln_bw(&imuDev, IPREG_SYS2_REG_131_ACCEL_UI_LPFBW_DIV_4);
    rc |= inv_imu_set_gyro_ln_bw(&imuDev, IPREG_SYS1_REG_172_GYRO_UI_LPFBW_DIV_4);
    rc |= inv_imu_select_accel_lp_clk(&imuDev, SMC_CONTROL_0_ACCEL_LP_CLK_RCOSC);

    if (useLn != 0) {
        if (accelEnable != 0) {
            rc |= inv_imu_set_accel_mode(&imuDev, PWR_MGMT0_ACCEL_MODE_LN);
        }
        if (gyroEnable != 0) {
            rc |= inv_imu_set_gyro_mode(&imuDev, PWR_MGMT0_GYRO_MODE_LN);
        }
    } else {
        if (accelEnable != 0) {
            rc |= inv_imu_set_accel_mode(&imuDev, PWR_MGMT0_ACCEL_MODE_LP);
        }
        if (gyroEnable != 0) {
            rc |= inv_imu_set_gyro_mode(&imuDev, PWR_MGMT0_GYRO_MODE_LP);
        }
    }

    if ((rc == 0) && (gyroEnable != 0)) {
        // 陀螺仪开启后等待内部启动稳定，避免首批数据处于无效状态。
        icm45686_delay_us(GYR_STARTUP_TIME_US);
    }

    return rc;
}

int icm45686_read_data(float accelMg[3], float gyroDps[3], float *temperatureDegC)
{
    inv_imu_sensor_data_t data;
    int rc;

    if ((accelMg == 0) || (gyroDps == 0) || (temperatureDegC == 0)) {
        return -1;
    }

    rc = inv_imu_get_register_data(&imuDev, &data);
    if (rc != 0) {
        return rc;
    }

    // 0x8000 是驱动定义的无效传感器值，不能当成真实角速度参与校准或解算。
    for (uint8_t axis = 0U; axis < 3U; ++axis) {
        if ((data.accel_data[axis] == INVALID_VALUE_FIFO) ||
            (data.gyro_data[axis] == INVALID_VALUE_FIFO)) {
            return INV_IMU_ERROR;
        }
    }

    accelMg[0] = ((float)data.accel_data[0] * 4.0f) / 32.768f;
    accelMg[1] = ((float)data.accel_data[1] * 4.0f) / 32.768f;
    accelMg[2] = ((float)data.accel_data[2] * 4.0f) / 32.768f;

    gyroDps[0] = ((float)data.gyro_data[0] * 1000.0f) / 32768.0f;
    gyroDps[1] = ((float)data.gyro_data[1] * 1000.0f) / 32768.0f;
    gyroDps[2] = ((float)data.gyro_data[2] * 1000.0f) / 32768.0f;

    *temperatureDegC = 25.0f + ((float)data.temp_data / 128.0f);
    return 0;
}
