/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <virtio_mmio_gpugl.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(virtio_mmio_gpugl, sc_core::sc_object*)