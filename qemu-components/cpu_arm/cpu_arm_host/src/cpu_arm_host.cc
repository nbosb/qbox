/*
 * This file is part of libqbox
 * Copyright (c) 2026 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <cpu_arm_host.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(cpu_arm_host, sc_core::sc_object*)