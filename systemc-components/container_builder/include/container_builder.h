/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */
#ifndef _GREENSOCS_BASE_COMPONENTS_CONTAINER_BUILDER_H
#define _GREENSOCS_BASE_COMPONENTS_CONTAINER_BUILDER_H

#include <cci_configuration>
#include <module_factory_container.h>
#include <module_factory_registery.h>
#include <scp/report.h>

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace gs {

/**
 * @brief A Container whose children are described by a configuration table.
 *
 * Everything below `<name>.config` is applied as if it was written directly below `<name>`, so one table can be
 * defined once and instantiated several times:
 *
 *   c1 = { moduletype = "container_builder"; config = my_table; }
 *   c2 = { moduletype = "container_builder"; config = my_table; }
 *
 * The sockets of the container are the aliases listed under `<name>.config.sockets`: an entry
 * `sockets.target_socket = "&router.target_socket"` makes `<name>.target_socket` stand for the socket
 * `<name>.router.target_socket`. Binds that name an alias are redirected to the socket behind it, and so are the
 * parameters (address, size, ...) that are set on the alias.
 *
 * An alias must name a socket below one of the children of the container (this may be an alias of a child that is a
 * container_builder itself). An alias that names anything else, such as another alias of the same container, is handled
 * like an alias of a socket that does not exist. Two aliases should not name the same socket: a warning is reported,
 * and what is set on both is applied in no particular order.
 */
class container_builder : public gs::ModuleFactory::ContainerDeferModulesConstruct
{
public:
    container_builder(sc_core::sc_module_name _name);
    ~container_builder() override = default;

protected:
    static std::vector<std::string> get_shared_socket_redirects(
        const std::map<std::string, std::string>& socket_redirects);

private:
    using cci_name_value = std::pair<std::string, cci::cci_value>;

    void import_config_table();
    void redirect_socket_params();
    void redirect_bind_params(std::vector<cci_name_value>& params);
    void forward_alias_params(const std::vector<cci_name_value>& params);
    std::optional<std::string> alias_of(const std::string& param_name) const;

    // alias name -> path of the socket it stands for (relative to this container)
    std::map<std::string, std::string> m_socket_redirects;
};
} // namespace gs

extern "C" void module_register();

#endif
