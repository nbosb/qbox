/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <vhost_user_vsock_pci.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(vhost_user_vsock_pci, sc_core::sc_object*, sc_core::sc_object*)
