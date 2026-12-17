/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <systemc>

#include <sifive-x280-rtl.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(cpu_sifive_X280, sc_core::sc_object*, /*char* */ std::string, uint64_t)