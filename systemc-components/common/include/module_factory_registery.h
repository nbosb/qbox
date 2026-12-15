/*
 * Copyright (c) 2022-2024 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef GREENSOCS_MODULE_FACTORY_REG_H
#define GREENSOCS_MODULE_FACTORY_REG_H

#include <cciutils.h>
#include <functional>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace gs {

/**
 * @brief Constructor of a registered sc_module type
 * The FactoryMaker carries the type information into the constructor functor, which extracts the (typed) constructor
 * arguments from a CCI value list.
 */
class module_constructor : public std::function<sc_core::sc_module*(sc_core::sc_module_name, cci::cci_value_list)>
{
    using std::function<sc_core::sc_module*(sc_core::sc_module_name, cci::cci_value_list)>::function;

    /* local 'apply' helper */
    template <typename _T, typename... U, size_t... I>
    static _T* new_t(sc_core::sc_module_name name, std::tuple<U...> tuple, std::index_sequence<I...>)
    {
        (void)tuple; // mark tupal as used for older compilers.
        return new _T(name, std::get<I>(tuple)...);
    }

    template <typename... U>
    static std::tuple<U...> convert_arguments(sc_core::sc_module_name name, cci::cci_value_list values)
    {
        int n = 0;
        try {
            return { values[n++].get<U>()... };
        } catch (...) {
            SC_REPORT_ERROR("GS CCI UTILS", ("CCI argument types dont match for module " + std::string(name)).c_str());
            throw;
        }
    }

    bool m_is_container = false;

public:
    /**
     * @brief The FactoryMaker carries the type information into the constructor functor.
     *
     * @tparam Templated over T(U..)
     */
    template <typename T, typename... U>
    class FactoryMaker
    {
    };

    bool is_container() const { return m_is_container; }

    /**
     * @brief Construct a new module constructor
     * If the cci params can not be converted to the correct types (or the
     * number of params is incorrect), the constructor generates errors.
     * @tparam templated over T(U..)
     */
    template <typename _T, typename... U>
    module_constructor(FactoryMaker<_T, U...>)
        : std::function<sc_core::sc_module*(sc_core::sc_module_name name, cci::cci_value_list v)>(
              [](sc_core::sc_module_name name, cci::cci_value_list v) -> sc_core::sc_module* {
                  if (sizeof...(U) != v.size()) {
                      SC_REPORT_ERROR("GS CCI UTILS",
                                      ("Wrong number of CCI arguments for module " + std::string(name)).c_str());
                      return nullptr;
                  }
                  auto tuple = convert_arguments<U...>(name, std::move(v));
                  auto is = std::make_index_sequence<sizeof...(U)>{};
                  return new_t<_T, U...>(name, std::move(tuple), is);
              })
    {
        m_is_container = std::is_base_of_v<container_module, _T>;
    }
};

namespace ModuleFactory {

std::unordered_map<std::string, gs::module_constructor>& GetStaticModuleRegistry();

struct ModuleRegistrationWrapper {
    ModuleRegistrationWrapper(const std::string& type, gs::module_constructor fac)
    {
        GetStaticModuleRegistry().emplace(type, std::move(fac));
    }
};

inline bool find_module_factory(const std::string& moduletype, gs::module_constructor& fac)
{
    const auto& registry = GetStaticModuleRegistry();
    auto it = registry.find(moduletype);
    if (it == registry.end()) {
        return false;
    }
    fac = it->second;
    return true;
}
} // namespace ModuleFactory
} // namespace gs

#define GSC_MODULE_REGISTER(__NAME__, ...)                                                          \
    static gs::ModuleFactory::ModuleRegistrationWrapper GS_MODULEFACTORY_moduleReg_inst_##__NAME__( \
        #__NAME__, gs::module_constructor(gs::module_constructor::FactoryMaker<__NAME__, ##__VA_ARGS__>()))

#define GSC_MODULE_REGISTER_C(__NAME__, ...)      \
    gs::ModuleFactory::ModuleRegistrationWrapper( \
        #__NAME__, gs::module_constructor(gs::module_constructor::FactoryMaker<__NAME__, ##__VA_ARGS__>()))

#endif
