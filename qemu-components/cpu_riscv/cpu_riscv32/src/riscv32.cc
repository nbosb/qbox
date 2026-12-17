/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <riscv32.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(cpu_riscv32, sc_core::sc_object*, uint64_t)
