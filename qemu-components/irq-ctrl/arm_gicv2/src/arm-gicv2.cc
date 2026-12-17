/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <arm-gicv2.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(arm_gicv2, sc_core::sc_object*)