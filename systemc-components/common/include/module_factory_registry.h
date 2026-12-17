/*
 * Copyright (c) 2022-2024 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef GREENSOCS_MODULE_FACTORY_REG_H
#define GREENSOCS_MODULE_FACTORY_REG_H

#include <cciutils.h>

#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace gs {
namespace ModuleFactory {

struct arg_error {
    const char* reason;
};

template <typename U>
using arg_value_t = std::remove_cv_t<std::remove_reference_t<U>>;

template <typename U>
arg_value_t<U> convert_arg(const std::string& s)
{
    using V = arg_value_t<U>;
    static_assert(!std::is_pointer_v<V> || std::is_same_v<V, sc_core::sc_object*>,
                  "QBOX_MODULE_EXPOSE: pointers must be sc_core::sc_object* (use dynamic_cast in the constructor)");

    if constexpr (std::is_pointer_v<V>) {
        if (s.empty() || s[0] != '&') {
            throw arg_error{ "expected an object reference starting with '&'" };
        }
        V value = sc_core::sc_find_object(s.c_str() + 1);
        if (!value) {
            throw arg_error{ "object not found (it must be constructed before its users)" };
        }
        return value;
    } else {
        cci::cci_value json;
        if constexpr (std::is_same_v<V, std::string>) {
            json = cci::cci_value(s);
        } else {
            try {
                json = cci::cci_value::from_json(s);
            } catch (const sc_core::sc_report&) {
                throw arg_error{ "not a valid value (expected for example 42, -1, 1.5 or true)" };
            }
        }

        V value{};
        if (!json.try_get(value)) {
            throw arg_error{ "can't be converted to the type of the constructor argument" };
        }
        return value;
    }
}

template <typename T, typename... U, size_t... I>
sc_core::sc_module* construct(const char* type, sc_core::sc_module_name& name, const std::vector<std::string>& args,
                              std::index_sequence<I...>)
{
    size_t i = 0; // the argument being converted, for the error message
    try {
        // braced init: the arguments are converted in order. The tuple owns the values for the whole constructor
        // call, also for reference parameters.
        std::tuple<arg_value_t<U>...> values{ (i = I, convert_arg<U>(args[I]))... };
        (void)values; // unused for modules without arguments
        return new T(name, std::get<I>(values)...);
    } catch (const arg_error& e) {
        SC_REPORT_ERROR("ModuleFactory", ("module " + std::string(name) + " (" + type + "), argument " +
                                          std::to_string(i) + " '" + args[i] + "': " + e.reason)
                                             .c_str());
        return nullptr;
    }
}

template <typename T, typename... U>
sc_core::sc_module* create(const char* type, sc_core::sc_module_name name, const std::vector<std::string>& args)
{
    static_assert(std::is_base_of_v<sc_core::sc_module, T>, "QBOX_MODULE_EXPOSE: type is not an sc_module");
    if (args.size() != sizeof...(U)) {
        SC_REPORT_ERROR("ModuleFactory",
                        ("Wrong number of arguments for module " + std::string(name) + " (" + type + "): expected " +
                         std::to_string(sizeof...(U)) + ", got " + std::to_string(args.size()))
                            .c_str());
        return nullptr;
    }
    return construct<T, U...>(type, name, args, std::index_sequence_for<U...>{});
}

} // namespace ModuleFactory
} // namespace gs

// The functions must be exported from the dynamic library, even if the library is built with hidden visibility.
// 'used' makes the compiler emit them although nothing in the translation unit calls them.
#if defined(_WIN32)
#define GSC_MODULE_EXPORT __declspec(dllexport)
#else
#define GSC_MODULE_EXPORT __attribute__((visibility("default"), used))
#endif

#define QBOX_MODULE_EXPOSE(__NAME__, ...)                                                 \
    extern "C" GSC_MODULE_EXPORT inline sc_core::sc_module* qbox_create_##__NAME__(       \
        sc_core::sc_module_name name, const std::vector<std::string>& args)               \
    {                                                                                     \
        return gs::ModuleFactory::create<__NAME__, ##__VA_ARGS__>(#__NAME__, name, args); \
    }                                                                                     \
    extern "C" GSC_MODULE_EXPORT inline bool qbox_is_container_##__NAME__()               \
    {                                                                                     \
        return std::is_base_of_v<gs::container_module, __NAME__>;                         \
    }

#endif
