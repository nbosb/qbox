/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <dmi_converter.h>
#include <module_factory_registry.h>

typedef gs::dmi_converter<> dmi_converter;

QBOX_MODULE_EXPOSE(dmi_converter)
