/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <loader.h>
#include <module_factory_registry.h>

typedef gs::loader<> loader;

QBOX_MODULE_EXPOSE(loader)