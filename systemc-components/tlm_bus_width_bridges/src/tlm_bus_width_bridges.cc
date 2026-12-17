/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <systemc>

#include <tlm_bus_width_bridges.h>
#include <module_factory_registry.h>

typedef gs::tlm_bus_width_bridges<32, 64> TLMBUSWIDTHBridgeFrom32To64;
typedef gs::tlm_bus_width_bridges<64, 32> TLMBUSWIDTHBridgeFrom64To32;

QBOX_MODULE_EXPOSE(TLMBUSWIDTHBridgeFrom32To64)
QBOX_MODULE_EXPOSE(TLMBUSWIDTHBridgeFrom64To32)
