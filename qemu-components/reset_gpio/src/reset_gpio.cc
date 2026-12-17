/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <reset_gpio.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(reset_gpio, sc_core::sc_object*)