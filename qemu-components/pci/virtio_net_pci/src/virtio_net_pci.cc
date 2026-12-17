/*
 * Copyright (c) 2026 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <virtio_net_pci.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(virtio_net_pci, sc_core::sc_object*, sc_core::sc_object*)