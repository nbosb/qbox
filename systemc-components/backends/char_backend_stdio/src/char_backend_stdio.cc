/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include "char_backend_stdio.h"
#include <module_factory_registry.h>

descriptor_t char_backend_stdio::stdin_fd;
console_mode_t char_backend_stdio::old_console_mode;
bool char_backend_stdio::old_console_mode_valid = false;

QBOX_MODULE_EXPOSE(char_backend_stdio)