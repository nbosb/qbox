/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include "container_builder.h"

#include <algorithm>
#include <string_view>
#include <unordered_map>

namespace gs {

/// The children of a container_builder are configured below `<name>.config`, its socket aliases below
/// `<name>.config.sockets`.
constexpr const char* config_table = "config";
constexpr const char* sockets_table = "sockets";

static constexpr bool starts_with(const std::string& s, const std::string& prefix)
{
    return s.compare(0, prefix.size(), prefix) == 0;
}

/// The entries of a bind value: its ';' separated parts, without the whitespace around them. Empty parts are left out.
static std::vector<std::string> split_bind_list(const std::string& value)
{
    static const char* const whitespace = " \t\n\r";
    std::vector<std::string> entries;
    for (size_t pos = 0; pos < value.size();) {
        const size_t end = std::min(value.find(';', pos), value.size());
        const size_t first = value.find_first_not_of(whitespace, pos);
        if (first < end) {
            entries.push_back(value.substr(first, value.find_last_not_of(whitespace, end - 1) + 1 - first));
        }
        pos = end + 1;
    }
    return entries;
}

/**
 * The bind entries that name a socket alias of a container, and what they are replaced by.
 *
 * A bind can name an alias by its full name (as `&top.container.alias`), or relative to the top level object (as
 * `&container.alias`). Whichever way the alias is named, it is replaced by the full name of the socket behind it. An
 * entry without the '&' is not a bind, so it is not redirected (the module factory ignores it).
 *
 * @param container the full name of the container
 * @param socket_redirects alias -> path of the socket behind it (relative to the container)
 * @return bind entry -> replacement entry
 */
static std::unordered_map<std::string, std::string> resolve_redirects(
    const std::string& container, const std::map<std::string, std::string>& socket_redirects)
{
    // the top level object's name is not part of a relative path (a top level container has no relative path)
    const size_t top_end = container.find('.');
    const std::string top_prefix = top_end == std::string::npos ? std::string() : container.substr(0, top_end + 1);

    std::unordered_map<std::string, std::string> redirects;
    for (const auto& [alias, internal_path] : socket_redirects) {
        const std::string alias_path = container + "." + alias;
        const std::string relative_alias_path = starts_with(alias_path, top_prefix)
                                                    ? alias_path.substr(top_prefix.size())
                                                    : alias_path;
        const std::string replacement = "&" + container + "." + internal_path;

        redirects.emplace("&" + alias_path, replacement);
        redirects.emplace("&" + relative_alias_path, replacement);
    }
    return redirects;
}

container_builder::container_builder(sc_core::sc_module_name _name)
    : gs::ModuleFactory::ContainerDeferModulesConstruct(_name)
{
    import_config_table();
    redirect_socket_params();
    ModulesConstruct();
}

/**
 * Apply the config table: `<name>.config.X` becomes `<name>.X`.
 *
 * The entries of `<name>.config.sockets` that start with a '&' are not copied, they define the socket aliases (see
 * redirect_socket_params()).
 */
void container_builder::import_config_table()
{
    const std::string container_name = name();
    const std::string table = container_name + "." + config_table;
    const std::string sockets = table + "." + sockets_table;

    bool table_found = false;
    for (const auto& param : m_broker.get_unconsumed_preset_values(
             [&](const cci_name_value& iv) { return starts_with(iv.first, table + "."); })) {
        table_found = true;

        // entry is a socket alias
        if (starts_with(param.first, sockets + ".") && param.second.is_string()) {
            const std::string_view internal_path = param.second.get_string().c_str();

            if (!internal_path.empty() && internal_path[0] == '&') {
                m_socket_redirects[param.first.substr(sockets.size() + 1)] = internal_path.substr(1);
            } else {
                SCP_WARN(()) << "Ignoring " << param.first << " = \"" << internal_path
                             << "\": a socket alias must name a socket as \"&<path>\"";
            }
        } else {
            // `<name>.config.X` -> `<name>.X`
            m_broker.set_preset_cci_value(std::string(container_name).append(param.first, table.size()), param.second);
        }

        // The entry has been taken over: lock it.
        m_broker.lock_preset_value(param.first);
    }

    if (!table_found) {
        SCP_WARN(()) << "No config table found for container_builder " << container_name;
        return;
    }

    // Don't complain about the rest of the table.
    m_broker.ignore_unconsumed_preset_values(
        [table](const cci_name_value& iv) { return starts_with(iv.first, table); });
}

/**
 * Apply the socket aliases: whatever refers to an alias is redirected to the socket behind it.
 *  - the binds that name an alias are changed to name the socket behind it
 *  - the parameters that are set on an alias (address, size, binds, ...) are copied to the socket behind it
 */
void container_builder::redirect_socket_params()
{
    if (m_socket_redirects.empty()) {
        return;
    }

    for (const auto& shared_redirect : get_shared_socket_redirects(m_socket_redirects)) {
        SCP_WARN(()) << "Two socket aliases of " << name() << " name the same socket: " << shared_redirect;
    }

    // Resolve bind targets before copying alias parameters to internal sockets and locking them, so copied .bind
    // values cannot retain unresolved aliases.
    auto params = m_broker.get_unconsumed_preset_values();
    redirect_bind_params(params);
    forward_alias_params(params);

    m_broker.ignore_unconsumed_preset_values(
        [this](const cci_name_value& iv) { return alias_of(iv.first).has_value(); });
}

/**
 * Change the binds that name an alias to name the socket behind it.
 *
 * @param params all the parameters, the changed binds are updated in it
 */
void container_builder::redirect_bind_params(std::vector<cci_name_value>& params)
{
    const auto redirects = resolve_redirects(name(), m_socket_redirects);

    for (auto& param : params) {
        if (param.first.find(".bind") == std::string::npos || !param.second.is_string()) {
            continue;
        }

        std::vector<std::string> entries = split_bind_list(param.second.get_string());

        bool redirected = false;
        for (auto& entry : entries) {
            const auto redirect = redirects.find(entry);
            if (redirect != redirects.end()) {
                entry = redirect->second;
                redirected = true;
            }
        }
        if (redirected) {
            std::string bind_list;
            for (const auto& entry : entries) {
                bind_list += (bind_list.empty() ? "" : ";") + entry;
            }
            param.second = cci::cci_value(bind_list);
            m_broker.set_preset_cci_value(param.first, param.second);
        }
    }
}

/**
 * Copy the parameters set on an alias to the socket behind it, and lock the originals.
 *
 * @param params all the parameters
 */
void container_builder::forward_alias_params(const std::vector<cci_name_value>& params)
{
    const std::string container_prefix = std::string(name()) + ".";

    for (const auto& param : params) {
        const std::optional<std::string> alias = alias_of(param.first);
        if (!alias) {
            continue;
        }

        // `<name>.<alias>.X` -> `<name>.<internal path>.X`
        const std::string internal_name = container_prefix + m_socket_redirects.at(*alias) +
                                          param.first.substr(container_prefix.length() + alias->length());
        m_broker.set_preset_cci_value(internal_name, param.second);
        m_broker.lock_preset_value(param.first);
    }
}

/** @return the alias that a parameter below this container is set on, or nothing if it is not set on an alias */
std::optional<std::string> container_builder::alias_of(const std::string& param_name) const
{
    // This is called for every parameter of the broker, and nearly all of them are not below this container: do not
    // allocate anything (such as the "<name>." prefix) before it is known that this one is.
    const std::string_view container_name = name();
    if (param_name.size() <= container_name.size() || param_name[container_name.size()] != '.' ||
        param_name.compare(0, container_name.size(), container_name) != 0) {
        return std::nullopt;
    }

    const size_t alias_begin = container_name.size() + 1;
    const size_t alias_end = param_name.find('.', alias_begin);
    if (alias_end == std::string::npos) {
        return std::nullopt;
    }

    std::string alias = param_name.substr(alias_begin, alias_end - alias_begin);
    return m_socket_redirects.count(alias) != 0 ? std::optional<std::string>(std::move(alias)) : std::nullopt;
}

std::vector<std::string> container_builder::get_shared_socket_redirects(
    const std::map<std::string, std::string>& socket_redirects)
{
    // internal path -> the first alias (by name) that names it
    std::unordered_map<std::string_view, std::string_view> first_alias;
    std::vector<std::string> shared_redirects;

    for (const auto& redirect : socket_redirects) {
        const auto inserted = first_alias.emplace(redirect.second, redirect.first);
        if (!inserted.second) {
            shared_redirects.push_back(std::string(inserted.first->second) + ", " + redirect.first + " -> " +
                                       redirect.second);
        }
    }
    return shared_redirects;
}

} // namespace gs

typedef gs::container_builder container_builder;
void module_register() { GSC_MODULE_REGISTER_C(container_builder); }
