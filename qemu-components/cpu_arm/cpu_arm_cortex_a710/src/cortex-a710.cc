/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <cortex-a710.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(cpu_arm_cortexA710, sc_core::sc_object*)