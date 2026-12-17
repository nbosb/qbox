/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include "reg_router.h"
#include <module_factory_registry.h>

typedef gs::reg_router<> reg_router;

QBOX_MODULE_EXPOSE(reg_router)