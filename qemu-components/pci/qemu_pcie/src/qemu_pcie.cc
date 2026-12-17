/*
 * Copyright (c) 2026 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <qemu_pcie.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(qemu_pcie, sc_core::sc_object*, sc_core::sc_object*)
