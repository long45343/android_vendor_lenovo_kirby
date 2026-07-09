# Audio bring-up supplement for TB321FU. Files are sourced from the adopted
# ZUX/ZUI 17.5 1.5.10.106 stock vendor image and keep the HIDL/PAL closure
# aligned with the shipped audio.primary.pineapple blob.

PRODUCT_PACKAGES += \
    aw882xx_cali \
    audioadsprpcd \
    audio.primary.pineapple \
    libVoiceSdk \
    libar-acdb \
    libar-gpr \
    libar-gsl \
    libar-pal \
    libats \
    liblistensoundmodel2vendor \
    liblx-ar_util \
    liblx-osal \
    libpdmapper \
    libpdnotifier \
    libvui_intf \
    sound_trigger.primary.pineapple \
    vendor.qti.hardware.ListenSoundModel@1.0 \
    vendor.qti.hardware.ListenSoundModel@1.0-impl \
    vendor.qti.hardware.AGMIPC@1.0-impl \
    vendor.qti.hardware.pal@1.0-impl

PRODUCT_COPY_FILES += \
    vendor/lenovo/TB321FU/proprietary/vendor/etc/card-defs.xml:$(TARGET_COPY_OUT_VENDOR)/etc/card-defs.xml \
    vendor/lenovo/TB321FU/proprietary/vendor/etc/Hapticsconfig.xml:$(TARGET_COPY_OUT_VENDOR)/etc/Hapticsconfig.xml \
    vendor/lenovo/TB321FU/proprietary/vendor/etc/usecaseKvManager.xml:$(TARGET_COPY_OUT_VENDOR)/etc/usecaseKvManager.xml \
    vendor/lenovo/TB321FU/proprietary/vendor/firmware/aw882xx_acf.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/aw882xx_acf.bin

PRODUCT_COPY_FILES += $(call find-copy-subdir-files,*,vendor/lenovo/TB321FU/proprietary/vendor/etc/acdbdata,$(TARGET_COPY_OUT_VENDOR)/etc/acdbdata)
