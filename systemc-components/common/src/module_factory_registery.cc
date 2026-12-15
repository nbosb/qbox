/*
 * Copyright (c) 2026 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <module_factory_registery.h>

/*
 * The registry of the module types registered with GSC_MODULE_REGISTER and GSC_MODULE_REGISTER_C. It is defined here,
 * in libqbox, so that the program and every dynamic library share a single instance. The function-local static makes
 * it safe to register from the static initialization of any translation unit.
 */
std::unordered_map<std::string, gs::module_constructor>& gs::ModuleFactory::GetStaticModuleRegistry()
{
    static std::unordered_map<std::string, gs::module_constructor> registry;
    return registry;
}
