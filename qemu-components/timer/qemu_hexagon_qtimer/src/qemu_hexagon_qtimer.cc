/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <qemu_hexagon_qtimer.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(qemu_hexagon_qtimer, sc_core::sc_object*)