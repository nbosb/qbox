/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <memory_dumper.h>
#include <module_factory_registry.h>

typedef gs::memory_dumper<> memory_dumper;

QBOX_MODULE_EXPOSE(memory_dumper)