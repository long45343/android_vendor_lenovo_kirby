# Lenovo TB321FU (`kirby`) proprietary vendor tree

This repository contains the generated-plus-curated proprietary payload for
Lenovo TB321FU. It is not a uniform extraction from one Stock generation, and
file presence alone does not prove that the product selects or consumes a
payload.

## Read first

Read these in order before extraction, regeneration, blob replacement, or
vendor-image work:

1. [Workspace operating rules](../../../AGENTS.md)
2. [Current handoff and active state](../../../device/lenovo/kirby/documents/tb321fu_active_progress.md)
3. [Current device/vendor/kernel maintenance guide](../../../device/lenovo/kirby/documents/20260810_m9.671_vendor_device_kernel_maintenance_guide.md), especially sections 6, 9, 10, and 12

The maintenance guide is the current authority for Stock-generation mapping,
exact hashes, generated-versus-curated ownership, and required regression
gates.

## Task-specific references

| Topic | Read before work |
| --- | --- |
| Extraction and fixups | [Device extraction contract](../../../device/lenovo/kirby/proprietary-files.txt), [extraction implementation](../../../device/lenovo/kirby/extract-files.py), and maintenance guide section 6.2 |
| Current static-check baseline | [M9.670 source/document consistency audit](../../../device/lenovo/kirby/documents/20260810_m9.670_source_documentation_consistency_audit.md) |
| Generated/curated ownership model | [Official-device integration model](../../../device/lenovo/kirby/documents/tb321fu_source_tree_cleanup_official_device_model.md) |
| Architecture and payload chronology | [Device/kernel/vendor design rationale](../../../device/lenovo/kirby/documents/20260809_tb321fu_device_kernel_vendor_design_rationale.md). Its older body is historical. |
| QTI Codec2 private ABI family | [M9.627 QTI video closure](../../../device/lenovo/kirby/documents/20260805_m9.627_qti_c2video_stock_hidl_abi_closure.md) |
| Camera/media release boundary | [M9.634 private release](../../../device/lenovo/kirby/documents/20260806_m9.633_m9.634_camera_avc_fallback_final_release.md) |
| Post-boot power payload | [M9.650 diagnosis](../../../device/lenovo/kirby/documents/20260809_m9.650_battery_drain_and_post_boot_power_regression.md), [M9.672 acceptance](../../../device/lenovo/kirby/documents/20260810_m9.672_m9650_unplugged_screen_off_power_closure.md) |
| Current component consumers | [Component quality matrix](../../../device/lenovo/kirby/documents/tb321fu_component_quality_matrix.md) |
| Stock and transaction safety | [Stock baseline and fallback rules](../../../.github/instructions/tb321fu-stock-baseline-and-fallbacks.md), [rework-prevention contract](../../../agent-instructions/rework-prevention.md) |

## Ownership map

- `proprietary/` contains extracted outputs and curated supplements.
- `Android.bp` and `kirby-vendor.mk` are primarily generated, with reviewed
  curated additions retained in Git history.
- `camera/`, `audio/`, `sensors/`, and `stock-vendor.mk` carry high-risk
  curated families and selection rules that must survive regeneration.
- `BoardConfigVendor.mk` is generated. Board policy remains in the device tree
  unless extract-utils explicitly owns it.

## Regeneration boundary

- Never regenerate and commit this repository without an explicit Stock
  package/hash, extract-utils revision, before/after hash ledger, and generated
  file diff.
- Preserve curated module names, `stem`, `prefer`, `overrides`, init/VINTF
  fragments, private dependency families, and copy destinations.
- The current strict staged-payload check reports two duplicate audio copy
  destinations and four staged-only dependency findings. These are recorded
  source/checker debt, not observed runtime failures.
- Prove each change through source selection, generated output, built image,
  runtime carrier, and a real consumer operation.
- This repository may contain unrelated dirty blob work. Do not clean, revert,
  or commit it as part of another task.
