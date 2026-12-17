/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include "gs_memory.h"
#include <module_factory_registry.h>

typedef gs::gs_memory<> gs_memory;

QBOX_MODULE_EXPOSE(gs_memory)