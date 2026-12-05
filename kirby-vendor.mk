#
# Automatically generated file. DO NOT MODIFY
#

PRODUCT_SOONG_NAMESPACES += \
    vendor/lenovo/kirby

# TB321FU adopted Stock camera, sensor, DRM, media, and companion payload
# supplements. Keep these curated module sets separate from the main generated
# namespace so Stock interface names do not collide with source-built ones.
$(call inherit-product, vendor/lenovo/kirby/camera/camera-vendor.mk)
$(call inherit-product, vendor/lenovo/kirby/sensors/sensors-vendor.mk)
$(call inherit-product, vendor/lenovo/kirby/stock-vendor.mk)

PRODUCT_COPY_FILES += \
    vendor/lenovo/kirby/proprietary/vendor/etc/audio/sku_pineapple/audio_effects.conf:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_pineapple/audio_effects.conf \
    vendor/lenovo/kirby/proprietary/vendor/etc/audio/sku_pineapple/audio_effects.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_pineapple/audio_effects.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/audio/sku_pineapple/mixer_paths_pineapple_qrd.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_pineapple/mixer_paths_pineapple_qrd.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_configuration.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/audio_policy_volumes.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_volumes.xml \
    vendor/lenovo/kirby/proprietary/vendor/bin/init.kernel.post_boot.sh:$(TARGET_COPY_OUT_VENDOR)/bin/init.kernel.post_boot.sh \
    vendor/lenovo/kirby/proprietary/vendor/bin/init.kernel.post_boot-pineapple.sh:$(TARGET_COPY_OUT_VENDOR)/bin/init.kernel.post_boot-pineapple.sh \
    vendor/lenovo/kirby/proprietary/vendor/bin/init.kernel.post_boot-pineapple_default_2_3_2_1.sh:$(TARGET_COPY_OUT_VENDOR)/bin/init.kernel.post_boot-pineapple_default_2_3_2_1.sh \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/hw/init.qcom.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.qcom.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/hw/init.qti.kernel.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.qti.kernel.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/hw/init.qti.ufs.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/hw/init.qti.ufs.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/init.qti.graphics.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.qti.graphics.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/init.time_daemon.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.time_daemon.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/init.vendor.wlan.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.vendor.wlan.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/prop_init.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/prop_init.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/qseecomd.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/qseecomd.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/vendor.lenovo.hardware.battery-service.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.lenovo.hardware.battery-service.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/vendor.lenovo.hardware.display-service.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.lenovo.hardware.display-service.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/vendor.lenovo.hardware.misc-service.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.lenovo.hardware.misc-service.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/vendor.lenovo.hardware.performance-service.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.lenovo.hardware.performance-service.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/vendor.lenovo.hardware.touchscreen-service.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.lenovo.hardware.touchscreen-service.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/vendor.qti.hardware.capabilityconfigstore@1.0-service.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.qti.hardware.capabilityconfigstore@1.0-service.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/vendor.qti.hardware.lights.service.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.qti.hardware.lights.service.rc \
    vendor/lenovo/kirby/proprietary/vendor/etc/seccomp_policy/codec2.vendor.base-arm64.policy:$(TARGET_COPY_OUT_VENDOR)/etc/seccomp_policy/codec2.vendor.base-arm64.policy \
    vendor/lenovo/kirby/proprietary/vendor/etc/seccomp_policy/codec2.vendor.ext-arm64.policy:$(TARGET_COPY_OUT_VENDOR)/etc/seccomp_policy/codec2.vendor.ext-arm64.policy \
    vendor/lenovo/kirby/proprietary/vendor/etc/media_codecs_c2_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_c2_audio.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/media_codecs_google_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_audio.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/media_codecs_google_c2_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_c2_audio.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/media_codecs.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/media_codecs_pineapple.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_pineapple.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/media_codecs_vendor_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_vendor_audio.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/powerhint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/powerhint.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/json.lst:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/json.lst \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lahai_aw963xx_0.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lahai_aw963xx_0.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lahai_aw963xx_0_sar_register_kirby.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lahai_aw963xx_0_sar_register_kirby.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lahai_mmc56x3x_0.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lahai_mmc56x3x_0.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lahai_stk3a5x_0.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lahai_stk3a5x_0.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lanai_bu52053nvx_0_kirby.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lanai_bu52053nvx_0_kirby.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lanai_default_sensors.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lanai_default_sensors.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lanai_dynamic_sensors.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lanai_dynamic_sensors.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lanai_dynamic_sensors_template.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lanai_dynamic_sensors_template.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/lanai_icm4x6xx_0_kirby.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/lanai_icm4x6xx_0_kirby.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/sensors/config/sns_direct_channel.json:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/config/sns_direct_channel.json \
    vendor/lenovo/kirby/proprietary/vendor/etc/wifi/kiwi_v2/WCNSS_qcom_cfg.ini:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/kiwi_v2/WCNSS_qcom_cfg.ini \
    vendor/lenovo/kirby/proprietary/vendor/etc/wifi/p2p_supplicant_overlay.conf:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/p2p_supplicant_overlay.conf \
    vendor/lenovo/kirby/proprietary/vendor/etc/wifi/vendor_cmd.xml:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/vendor_cmd.xml \
    vendor/lenovo/kirby/proprietary/vendor/firmware/wlan/qca_cld/kiwi_v2/WCNSS_qcom_cfg.ini:$(TARGET_COPY_OUT_VENDOR)/firmware/wlan/qca_cld/kiwi_v2/WCNSS_qcom_cfg.ini \
    vendor/lenovo/kirby/proprietary/vendor/firmware/wlan/qca_cld/kiwi_v2/wlan_mac.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/wlan/qca_cld/kiwi_v2/wlan_mac.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/gen70900_aqe.fw:$(TARGET_COPY_OUT_VENDOR)/firmware/gen70900_aqe.fw \
    vendor/lenovo/kirby/proprietary/vendor/firmware/gen70900_sqe.fw:$(TARGET_COPY_OUT_VENDOR)/firmware/gen70900_sqe.fw \
    vendor/lenovo/kirby/proprietary/vendor/firmware/gen70900_zap.mbn:$(TARGET_COPY_OUT_VENDOR)/firmware/gen70900_zap.mbn \
    vendor/lenovo/kirby/proprietary/vendor/firmware/gen71100_gmu.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/gen71100_gmu.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/gen71100_sqe.fw:$(TARGET_COPY_OUT_VENDOR)/firmware/gen71100_sqe.fw \
    vendor/lenovo/kirby/proprietary/vendor/firmware/gen71100_zap.mbn:$(TARGET_COPY_OUT_VENDOR)/firmware/gen71100_zap.mbn \
    vendor/lenovo/kirby/proprietary/vendor/firmware/gmu_gen70900.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/gmu_gen70900.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/vpu33_4v.mbn:$(TARGET_COPY_OUT_VENDOR)/firmware/vpu33_4v.mbn \
    vendor/lenovo/kirby/proprietary/vendor/firmware/novatek_ts_boe_fw.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/novatek_ts_boe_fw.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/novatek_ts_boe_mp.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/novatek_ts_boe_mp.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/novatek_ts_csot_fw.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/novatek_ts_csot_fw.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/novatek_ts_csot_mp.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/novatek_ts_csot_mp.bin

PRODUCT_PACKAGES += \
    btaudio_offload_if \
    eglSubDriverAndroid \
    libEGL_adreno \
    libGLESv1_CM_adreno \
    libGLESv2_adreno \
    libq3dtools_adreno \
    android.hardware.audio.effect@7.0-impl \
    android.hardware.audio@7.1-impl \
    android.hardware.bluetooth.audio-impl-qti \
    android.hardware.bluetooth@1.0-impl-qti \
    android.hardware.bluetooth@1.1-impl-qti \
    android.hardware.bluetooth@1.1-service-qti \
    audio.bluetooth_qti.default \
    android.hardware.graphics.mapper@4.0-impl-qti-display \
    android.hardware.soundtrigger@2.3-impl \
    audio.primary.pineapple \
    audio.r_submix.default \
    audio.usb.default \
    gralloc.default \
    libqtigatekeeper \
    sensors.dynamic_sensor_hal \
    vendor.qti.hardware.bluetooth_audio@2.0-impl \
    vendor.qti.hardware.bluetooth_audio@2.1-impl \
    vendor.qti.hardware.bluetooth_sar@1.1-impl \
    vendor.qti.hardware.btconfigstore@1.0-impl \
    vendor.qti.hardware.btconfigstore@2.0-impl \
    vendor.qti.hardware.bttpi-impl \
    vendor.qti.hardware.capabilityconfigstore@1.0-impl \
    vulkan.adreno \
    libOpenCL \
    libOpenCL_adreno \
    libQSEEComAPI \
    lib_bt_aptx \
    lib_bt_ble \
    lib_bt_bundle \
    libbt-hidlclient \
    libaacvibrator \
    libadreno_app_profiles \
    libadreno_utils \
    libagm \
    libagm_compress_plugin \
    libagm_mixer_plugin \
    libagm_pcm_plugin \
    libagmclient \
    libagmmixer \
    libar-gsl \
    libarmemlog \
    libaudio_log_utils \
    libbluetooth_audio_session \
    libbluetooth_audio_session_aidl_qti \
    libbluetooth_audio_session_qti \
    libbluetooth_audio_session_qti_2_1 \
    libbtnv \
    libcert_parse.wpa_s \
    libdiag \
    libdisp-aba \
    libdisplayconfig.qti \
    libdisplaydebug \
    libdisplayqos \
    libdisplayskuutils \
    libdrmfs \
    libdrmtime \
    libGPreqcancel \
    libGPreqcancel_svc \
    libgralloc.qti \
    libgralloccore \
    libgrallocutils \
    libgpt \
    libgsl \
    libidl \
    libkeymasterdeviceutils \
    libkeymasterutils \
    libCB \
    libllvm-glnext \
    libllvm-qgl \
    libllvm-qcom \
    libminkdescriptor \
    libminksocket_vendor \
    libops \
    libpalclient \
    libqcbor \
    libqdMetaData \
    libqdcm-algo \
    libqdcm-json-mode-parser \
    libqdcm-mode-parser \
    libqdutils \
    libqmi_cci \
    libqmi_common_so \
    libqmi_encdec \
    libqmiservices \
    libqrtr \
    libqisl \
    libqspm-mem-utils-vendor \
    libqtikeymint \
    librpmb \
    libsdedrm \
    libsdm-color \
    libsdm-disp-vndapis \
    libsnapdragoncolor-qdcm \
    libsoc_helper \
    libspl \
    libssd \
    libtime_genoff \
    libtinyxml2_1 \
    libwfddisplayconfig_vendor \
    vendor.aac.hardware.richtap.vibrator-V1-ndk_platform \
    vendor.lenovo.hardware.battery-V3-ndk \
    vendor.lenovo.hardware.display-V2-ndk \
    vendor.lenovo.hardware.misc-V1-ndk \
    vendor.lenovo.hardware.performance-V1-ndk \
    vendor.lenovo.hardware.touchscreen-V2-ndk \
    vendor.qti.hardware.bluetooth_sar@1.0 \
    vendor.qti.hardware.bluetooth_sar@1.1 \
    vendor.qti.hardware.bttpi-V3-ndk \
    vendor.qti.hardware.fm@1.0 \
    vendor.qti.hardware.qdutils_disp@1.0 \
    vendor.qti.qspmhal-V1-ndk \
    mixer_paths_pineapple_cdp.xml \
    mixer_paths_pineapple_mtp.xml \
    resourcemanager_pineapple_qrd.xml \
    display_id_4630947039571902851.xml \
    lahai_qmc630x_0.json \
    thermal-engine_battery_0.conf \
    thermal-engine_common_0.conf \
    thermal-engine_cpu_0.conf \
    vendor.lenovo.hardware.battery-service \
    vendor.lenovo.hardware.display-service \
    vendor.lenovo.hardware.misc-service \
    vendor.lenovo.hardware.performance-service \
    vendor.lenovo.hardware.touchscreen-service \
    vendor.qti.hardware.capabilityconfigstore@1.0-service \
    vendor.qti.hardware.lights.service \
    vendor.qti.hardware.memtrack-service \
    vendor.qti.hardware.vibrator.impl \
    vendor.qti.hardware.vibrator.service \
    qseecomd \
    system_dlkm_modprobe \
    vendor_modprobe \
    time_daemon

# Display services (added Phase 2)
PRODUCT_PACKAGES += \
    tb321fu_android_graphics_mapper_qti_display_manifest \
    init.qti.display_boot.rc \
    init.qti.display_boot.sh \
    tb321fu_vendor_qti_display_allocator_init_rc \
    tb321fu_vendor_qti_display_allocator_manifest \
    tb321fu_vendor_qti_display_composer_init_rc \
    tb321fu_vendor_qti_display_composer_manifest \
    tb321fu_vendor_qti_display_demura_init_rc \
    tb321fu_vendor_qti_display_demura_manifest \
    vendor.qti.hardware.display.allocator-service \
    vendor.qti.hardware.display.composer-service \
    vendor.qti.hardware.display.color-service \
    vendor.qti.hardware.display.demura-service \
    libsdmcore \
    libqservice \
    libhistogram \
    libgpu_tonemapper \
    libsdmutils \
    libmemutils \
    libfilefinder \
    tb321fu_stock_libdrm \
    tb321fu_stock_libdrmutils \
    libvmmem \
    tb321fu_stock_vendor_qti_display_mapper_2_0 \
    tb321fu_stock_vendor_qti_display_mapper_3_0 \
    tb321fu_stock_vendor_qti_display_mapper_4_0 \
    tb321fu_stock_vendor_qti_display_mapperextensions_1_0 \
    tb321fu_stock_vendor_qti_display_mapperextensions_1_1 \
    tb321fu_stock_vendor_qti_display_mapperextensions_1_2 \
    tb321fu_stock_vendor_qti_display_mapperextensions_1_3 \
    tb321fu_stock_vendor_qti_display_config_v5_ndk \
    tb321fu_stock_vendor_qti_display_config_v7_ndk \
    tb321fu_stock_vendor_qti_display_config_v11_ndk \
    tb321fu_stock_vendor_qti_display_demura_v1_ndk \
    vendor.qti.hardware.display.color-V1-ndk \
    vendor.qti.hardware.display.postproc-V1-ndk

# Display service init rc files (COPY_FILES)
PRODUCT_COPY_FILES += \
    vendor/lenovo/kirby/proprietary/vendor/etc/init/vendor.qti.hardware.display.color-service.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.qti.hardware.display.color-service.rc


# PD mapper / Peripheral manager (Phase 2)
PRODUCT_PACKAGES += \
    pd-mapper \
    pm-service \
    pm-proxy \
    libjson \
    libqmi_csi \
    libmdmdetect \
    libperipheral_client

# SSG TrustZone daemon path used by Bluetooth peripheral registration.
PRODUCT_PACKAGES += \
    ssgqmigd \
    ssgtzd \
    tb321fu_ssg_ta_config \
    tb321fu_ssg_tz_whitelist \
    libconfigdb \
    libdsi_netctrl \
    libdsutils \
    libnicm \
    libnicm_dsi \
    libnicm_utils \
    libqdi \
    libqmi \
    libqmi_client_helper \
    libqmi_client_qmux \
    libxml

PRODUCT_COPY_FILES += \
    vendor/lenovo/kirby/proprietary/vendor/bt_firmware/.keep:$(TARGET_COPY_OUT_VENDOR)/bt_firmware/.keep

# Audio service binaries and libs (Phase 2)
PRODUCT_PACKAGES += \
    android.hardware.audio.service_64 \
    vendor.qti.media.c2audio@1.0-service \
    sound_trigger.primary.pineapple \
    libsndcardparser

# QTI Codec2 support. The video C2 service is a lazy HIDL HAL: init keeps the
# service disabled until the framework requests the default IComponentStore.
PRODUCT_PACKAGES += \
    android.hardware.media.c2@1.0.vendor \
    android.hardware.media.c2@1.1.vendor \
    android.hardware.media.c2@1.2.vendor \
    libavservices_minijail.vendor \
    libcodec2.vendor \
    libcodec2_hidl@1.0.vendor \
    libcodec2_hidl@1.1.vendor \
    libcodec2_hidl@1.2.vendor \
    tb321fu_row_android_hardware_media_c2_1_0 \
    tb321fu_row_libcodec2_hidl_1_0 \
    tb321fu_zui_android_hardware_media_c2_1_0_qti \
    tb321fu_zui_android_hardware_media_c2_1_1_qti \
    tb321fu_zui_android_hardware_media_c2_1_2_qti \
    tb321fu_zui_libcodec2_hidl_1_0_qti \
    tb321fu_zui_libcodec2_hidl_1_1_qti \
    tb321fu_zui_libcodec2_hidl_1_2_qti \
    libcodec2_shim \
    libcodec2_vndk.vendor \
    libqcodec2_base \
    libqcodec2_basecodec \
    libqcodec2_core \
    libqcodec2_cvpfilter \
    libqcodec2_filterbase \
    libqcodec2_hooks \
    libqcodec2_imgtxrfilter \
    libqcodec2_mockfilter \
    libqcodec2_platform \
    libqcodec2_streaminteg_filter \
    libqcodec2_utils \
    libqcodec2_v4l2codec \
    libvideotxr \
    qti.video.utils.videobufferlayout \
    vendor.qti.media.c2@1.0-service

# Audio config files (pineapple SKU)
PRODUCT_COPY_FILES += \
    vendor/lenovo/kirby/proprietary/vendor/etc/audio/sku_pineapple/audio_effects.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_pineapple/audio_effects.xml \
    vendor/lenovo/kirby/proprietary/vendor/etc/audio/sku_pineapple/mixer_paths_pineapple_qrd.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_pineapple/mixer_paths_pineapple_qrd.xml \



# Thermal HAL (Phase 2)
PRODUCT_PACKAGES += \
    android.hardware.thermal-service.qti

PRODUCT_COPY_FILES += \

# KeyMint / Gatekeeper / QSEECom (Phase 2)
PRODUCT_PACKAGES += \
    android.hardware.gatekeeper-service-qti \
    android.hardware.gatekeeper-service-spu-qti \
    android.hardware.security.keymint-V2-lnv \
    android.hardware.security.sharedsecret-V2-lnv \
    android.hardware.security.keymint-service-qti \
    vendor.qti.hardware.qseecom@1.0-service \
    vendor.qti.hardware.qseecom-V1-ndk \
    vendor.qti.hardware.qseecom@1.0 \
    vendor.qti.hardware.qseecom@1.0-impl \
    vendor.qti.hardware.secureprocessor \
    vendor.qti.hardware.secureprocessor@1.0 \
    vendor.qti.hardware.secureprocessor.common-V1-ndk \
    vendor.qti.hardware.secureprocessor.common-helper \
    vendor.qti.hardware.secureprocessor.common@1.0 \
    vendor.qti.hardware.secureprocessor.common@1.0-helper \
    vendor.qti.hardware.secureprocessor.config-V1-ndk \
    vendor.qti.hardware.secureprocessor.config@1.0 \
    vendor.qti.hardware.secureprocessor.device-V1-ndk \
    vendor.qti.hardware.secureprocessor.device@1.0 \
    vendor.qti.hardware.spu-service \
    vendor.qti.hardware.spu-V2-ndk \
    vendor.qti.spu@1.0 \
    vendor.qti.spu@1.1 \
    vendor.qti.spu@1.1-service \
    vendor.qti.spu@2.0 \
    vendor.qti.spu@2.0-service \
    libQSEEComAPI \
    libkeymaster_messages \
    libkeymasterdeviceutils \
    libkeymasterprovision \
    libkeymasterutils \
    libqtikeymaster4 \
    libspuqtigatekeeper \
    libspukeymint \
    libspukeymintdeviceutils \
    libspukeymintprovision \
    libspukeymintutils \
    libqti-utils \
    libspcom

PRODUCT_COPY_FILES += \

# F v9 dual-motor RichTap binary/configuration payload.
PRODUCT_COPY_FILES += \
    vendor/lenovo/kirby/proprietary/vendor/etc/aac_richtap_l.config:$(TARGET_COPY_OUT_VENDOR)/etc/aac_richtap_l.config \
    vendor/lenovo/kirby/proprietary/vendor/etc/aac_richtap_r.config:$(TARGET_COPY_OUT_VENDOR)/etc/aac_richtap_r.config \
    vendor/lenovo/kirby/proprietary/vendor/firmware/100_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/100_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/101_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/101_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/102_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/102_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/103_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/103_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/104_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/104_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/105_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/105_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/106_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/106_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/107_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/107_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/108_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/108_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/109_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/109_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/110_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/110_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/111_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/111_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/112_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/112_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/113_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/113_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/114_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/114_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/115_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/115_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/116_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/116_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/117_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/117_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/118_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/118_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/119_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/119_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/144_Haptic_Left_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/144_Haptic_Left_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/144_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/144_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/145_Haptic_Left_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/145_Haptic_Left_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/145_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/145_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/146_Haptic_Left_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/146_Haptic_Left_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/146_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/146_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/147_Haptic_Left_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/147_Haptic_Left_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/147_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/147_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/148_Haptic_Left_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/148_Haptic_Left_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/148_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/148_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/149_Haptic_Left_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/149_Haptic_Left_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/149_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/149_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/150_Haptic_Left_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/150_Haptic_Left_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/150_Haptic_Right_RTP.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/150_Haptic_Right_RTP.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/aw8697_haptic.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/aw8697_haptic.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/aw8697_rtp.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/aw8697_rtp.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/haptic_ram.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/haptic_ram.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/haptic_rtp.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/haptic_rtp.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/haptic_rtp_auto_sin.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/haptic_rtp_auto_sin.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/haptic_rtp_dual_test.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/haptic_rtp_dual_test.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/haptic_rtp_lighthouse.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/haptic_rtp_lighthouse.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/haptic_rtp_osc_24K_5s.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/haptic_rtp_osc_24K_5s.bin \
    vendor/lenovo/kirby/proprietary/vendor/firmware/haptic_rtp_silk.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/haptic_rtp_silk.bin

# Qualcomm Android-to-genoff/RTC writeback; sign for this ROM's platform seinfo.
PRODUCT_PACKAGES += TimeService
