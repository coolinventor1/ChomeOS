obj-$(CONFIG_QTI_SENSORS_GEN3) += \
	cam_actuator/ \
	cam_cci/ \
	cam_csiphy/ \
	cam_eeprom/ \
	cam_res_mgr/ \
	cam_sensor/ \
	cam_sensor_io/ \
	cam_sensor_utils/ \
	cam_ois/

ifneq (,$(filter $(CONFIG_QTI_FLASH_GEN3),y m))
	obj-$(CONFIG_QTI_SENSORS_GEN3) += cam_flash/
endif
