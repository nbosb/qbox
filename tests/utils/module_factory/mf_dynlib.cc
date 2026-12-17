/*
 * Copyright (c) 2026 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * A library with two modules, loaded by module_factory_test by name: it is not linked to the test.
 */

#include <string>
#include <systemc>

#include <module_factory_registry.h>

struct mf_dyn_mod : sc_core::sc_module {
    sc_core::sc_attribute<int> value;

    mf_dyn_mod(const sc_core::sc_module_name& n, int v): sc_core::sc_module(n), value("value", v)
    {
        add_attribute(value);
    }
};

struct mf_dyn_mod2 : sc_core::sc_module {
    explicit mf_dyn_mod2(const sc_core::sc_module_name& n): sc_core::sc_module(n) {}
};

QBOX_MODULE_EXPOSE(mf_dyn_mod, int)
QBOX_MODULE_EXPOSE(mf_dyn_mod2)
