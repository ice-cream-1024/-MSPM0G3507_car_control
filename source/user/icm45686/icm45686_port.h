#ifndef ICM45686_PORT_H
#define ICM45686_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

int icm45686_setup(int useLn, int accelEnable, int gyroEnable);
int icm45686_read_data(float accelMg[3], float gyroDps[3], float *temperatureDegC);

#ifdef __cplusplus
}
#endif

#endif // ICM45686_PORT_H
