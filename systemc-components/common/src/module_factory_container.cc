/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include "module_factory_container.h"
#include "module_factory_registry.h"
#include "dynlib_loader.h"

#include <unordered_map>

#if defined(_WIN32)
#include <windows.h>
#endif

struct ModuleSymbols {
    using create_fn = sc_core::sc_module* (*)(sc_core::sc_module_name, const std::vector<std::string>&);

    create_fn create;  ///< qbox_create_<type>
    bool is_container; ///< qbox_is_container_<type>(): the module is a gs::container_module
};

static std::unordered_map<std::string, qemu::LibraryLoaderIface::LibraryIfacePtr> libraries;
static std::unordered_map<std::string, ModuleSymbols> modules;

static const ModuleSymbols* register_symbols(const std::string& type, void* create, void* is_container)
{
    if (!create) {
        return nullptr;
    }
    ModuleSymbols symbols{ reinterpret_cast<ModuleSymbols::create_fn>(create),
                           is_container && reinterpret_cast<bool (*)()>(is_container)() };
    return &modules.emplace(type, symbols).first->second;
}

const ModuleSymbols* find_in_library(const std::string& library, const std::string& type)
{
    qemu::LibraryLoaderIface::LibraryIfacePtr& lib = libraries[library];
    if (!lib) {
        qemu::LibraryLoaderIface& loader = qemu::get_default_lib_loader();
        const std::string file = library.empty() ? "" : library + "." + loader.get_lib_ext();
        lib = loader.load_library(file);
        if (!lib) {
            SCP_FATAL("ModuleFactory") << "Failed to open library " << file << ": " << loader.get_last_error();
        }
    }
    return register_symbols(type, lib->get_symbol(("qbox_create_" + type).c_str()),
                            lib->get_symbol(("qbox_is_container_" + type).c_str()));
}

#if defined(_WIN32)
/*
 * On Windows, GetProcAddress on the executable does not search the DLLs it imports (unlike dlsym on POSIX). The
 * modules defined in the qbox library itself (Container, QemuInstance, ...) are therefore looked up in the module
 * containing this code.
 */
static const ModuleSymbols* find_in_this_module(const std::string& type)
{
    HMODULE self = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&find_in_this_module), &self)) {
        return nullptr;
    }
    return register_symbols(type, reinterpret_cast<void*>(GetProcAddress(self, ("qbox_create_" + type).c_str())),
                            reinterpret_cast<void*>(GetProcAddress(self, ("qbox_is_container_" + type).c_str())));
}
#endif

const ModuleSymbols* find_module_symbols(const std::string& type, const std::string& library)
{
    auto found = modules.find(type);
    if (found != modules.end()) {
        return &found->second;
    }
    if (const ModuleSymbols* symbols = find_in_library("", type)) {
        return symbols;
    }
#if defined(_WIN32)
    if (const ModuleSymbols* symbols = find_in_this_module(type)) {
        return symbols;
    }
#endif
    return library.empty() ? nullptr : find_in_library(library, type);
}

std::vector<std::string> args_to_strings(const cci::cci_value_list& args)
{
    std::vector<std::string> strings;
    for (size_t i = 0; i < args.size(); i++) {
        const auto arg = args[i];
        strings.push_back(arg.is_string() ? std::string(arg.get_string()) : arg.to_json());
    }
    return strings;
}

namespace gs {
namespace ModuleFactory {

std::string ContainerBase::get_library_name(const std::string& config_name)
{
    for (const char* key : { ".dylib_path", ".moduletype" }) {
        if (m_broker.has_preset_value(config_name + key)) {
            return m_broker.get_preset_cci_value(config_name + key).get_string();
        }
    }
    return "";
}

sc_core::sc_module* ContainerBase::construct_module(std::string moduletype, sc_core::sc_module_name name,
                                                    cci::cci_value_list args)
{
    const ModuleSymbols* symbols = find_module_symbols(
        moduletype, get_library_name(std::string(sc_module::name()) + "." + std::string(name)));
    if (!symbols) {
        SC_REPORT_ERROR("ModuleFactory", ("Can't find module type: " + moduletype).c_str());
        __builtin_unreachable();
    }

    sc_core::sc_module* mod = symbols->create(name, args_to_strings(args));
    if (!mod) {
        SC_REPORT_ERROR("ModuleFactory", ("Null module type: " + moduletype).c_str());
        __builtin_unreachable();
    }
    m_constructedModules.emplace_back(mod);
    return mod;
}

bool ContainerBase::is_container_config(const std::string& config_name)
{
    if (m_broker.has_preset_value(config_name + ".dont_construct")) {
        return dynamic_cast<container_module*>(sc_core::sc_find_object(config_name.c_str())) != nullptr;
    }

    const cci::cci_value module_type = m_broker.get_preset_cci_value(config_name + ".moduletype");
    if (!module_type.is_string()) {
        return false;
    }

    // The module's library must be loaded before planning nested dependencies.
    const ModuleSymbols* symbols = find_module_symbols(std::string(module_type.get_string()),
                                                       get_library_name(config_name));
    return symbols && symbols->is_container;
}

} // namespace ModuleFactory
} // namespace gs

QBOX_MODULE_EXPOSE(Container)
QBOX_MODULE_EXPOSE(ContainerDeferModulesConstruct)
QBOX_MODULE_EXPOSE(ContainerWithArgs, sc_core::sc_object*)
