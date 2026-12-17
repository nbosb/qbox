
/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include "pll.h"
#include <module_factory_registry.h>

typedef gs::pll<> pll;

QBOX_MODULE_EXPOSE(pll)