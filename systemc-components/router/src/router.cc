/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include "router.h"
#include <module_factory_registry.h>

typedef gs::router<> router;

QBOX_MODULE_EXPOSE(router)