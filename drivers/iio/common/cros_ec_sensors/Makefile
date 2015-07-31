#
# Makefile for sensors seen through the ChromeOS EC sensor hub.
#
cros-ec-sensors-y := cros_ec_sensors.o cros_ec_sensors_core.o
cros-ec-ring-y := cros_ec_sensors_ring.o cros_ec_sensors_core.o

obj-$(CONFIG_IIO_CROS_EC_SENSORS) += cros-ec-sensors.o
obj-$(CONFIG_IIO_CROS_EC_SENSORS_RING) += cros-ec-ring.o
