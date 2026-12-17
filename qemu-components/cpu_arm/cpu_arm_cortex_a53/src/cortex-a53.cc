/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <cortex-a53.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(cpu_arm_cortexA53, sc_core::sc_object*)