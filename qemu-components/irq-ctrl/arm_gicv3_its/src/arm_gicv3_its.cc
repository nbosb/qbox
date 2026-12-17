/*
 * Copyright (c) 2025 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <module_factory_registry.h>
#include <arm_gicv3_its.h>

QBOX_MODULE_EXPOSE(arm_gicv3_its, sc_core::sc_object*, sc_core::sc_object*)