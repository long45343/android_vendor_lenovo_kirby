# Sensors/QSH bring-up supplement for TB321FU. Files are sourced from the
# adopted ZUX/ZUI 17.5 1.5.10.106 stock vendor image.

PRODUCT_PACKAGES += \
    tb321fu_sensors_qti \
    tb321fu_sensors_sscrpcd \
    tb321fu_sensorscalibrate_service \
    tb321fu_sensors_hal_qsh \
    tb321fu_sensors_libqsh \
    tb321fu_sensors_libqsh_ble_pb \
    tb321fu_sensors_libqsh_wifi_test \
    tb321fu_sensors_libsensorslog \
    tb321fu_sensors_libsensorcal \
    tb321fu_sensors_libsns_device_mode_stub \
    tb321fu_sensors_libsns_dynamic_loader_stub \
    tb321fu_sensors_libsns_registry_skel \
    tb321fu_sensors_libsns_remote_proc_state_stub \
    tb321fu_sensors_libsnsapi_full \
    tb321fu_sensors_libsnsdiaglog \
    tb321fu_sensors_libsnsutils \
    tb321fu_sensors_libssc_default_listener \
    tb321fu_sensorscalibrate_v1_ndk \
    libhidparser

PRODUCT_COPY_FILES += \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/hals.conf:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/hals.conf \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/sns_reg_config:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/sns_reg_config

TB321FU_SENSOR_CONFIG_BASE := vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config
TB321FU_SENSOR_CONFIG_GENERATED := \
    json.lst \
    lahai_aw963xx_0.json \
    lahai_aw963xx_0_sar_register_kirby.json \
    lahai_mmc56x3x_0.json \
    lahai_qmc630x_0.json \
    lahai_stk3a5x_0.json \
    lanai_bu52053nvx_0_kirby.json \
    lanai_default_sensors.json \
    lanai_dynamic_sensors.json \
    lanai_dynamic_sensors_template.json \
    lanai_icm4x6xx_0_kirby.json \
    sns_direct_channel.json

TB321FU_SENSOR_CONFIG_SUPPLEMENT := $(filter-out \
    $(addprefix $(TB321FU_SENSOR_CONFIG_BASE)/,$(TB321FU_SENSOR_CONFIG_GENERATED)), \
    $(wildcard $(TB321FU_SENSOR_CONFIG_BASE)/*))

PRODUCT_COPY_FILES += $(foreach f,$(TB321FU_SENSOR_CONFIG_SUPPLEMENT),\
    $(f):$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/$(notdir $(f)))
