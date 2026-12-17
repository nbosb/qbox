/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <qemu-instance.h>
#include <module_factory_registry.h>

QBOX_MODULE_EXPOSE(QemuInstanceManager)
QBOX_MODULE_EXPOSE(QemuInstance, sc_core::sc_object*, std::string)
