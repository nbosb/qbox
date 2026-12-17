/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <riscv-aclint-mtimer.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(riscv_aclint_mtimer, sc_core::sc_object*)