-- Configuration table for container1 with nested hierarchy
container1_config = {
    initiator1 = {
        moduletype = "InitiatorTester";
        initiator_socket = {bind = "&router.target_socket"};
    };

    router = {
        moduletype = "router";
    };

    memory_a = {
        moduletype = "gs_memory";
        target_socket = {
            address = 0x40000000;
            size = 0x1000;
            bind = "&router.initiator_socket";
        };
    };

    memory_b = {
        moduletype = "gs_memory";
        target_socket = {
            address = 0x50000000;
            size = 0x1000;
            bind = "&router.initiator_socket";
        };
    };

    nested_container = {
        moduletype = "Container";

        initiator_nested = {
            moduletype = "InitiatorTester";
            initiator_socket = {bind = "&router_nested.target_socket"};
        };

        router_nested = {
            moduletype = "router";
        };

        memory_nested = {
            moduletype = "gs_memory";
            target_socket = {
                address = 0x60000000;
                size = 0x1000;
                bind = "&router_nested.initiator_socket";
            };
        };
    };

    sockets = {
        external_initiator_to_router = "&router.target_socket";
        router_to_external = "&router.initiator_socket";
    };
};

-- Configuration table for container2
container2_config = {
    initiator2 = {
        moduletype = "InitiatorTester";
        initiator_socket = {bind = "&router.target_socket"};
    };

    router = {
        moduletype = "router";
    };

    memory_x = {
        moduletype = "gs_memory";
        target_socket = {
            address = 0x70000000;
            size = 0x1000;
            bind = "&router.initiator_socket";
        };
    };

    memory_y = {
        moduletype = "gs_memory";
        target_socket = {
            address = 0x80000000;
            size = 0x1000;
            bind = "&router.initiator_socket";
        };
    };

    sockets = {
        external_initiator_to_router = "&router.target_socket";
        router_to_external = "&router.initiator_socket";
    };
};

-- Configuration table for an exported socket alias. The address and size that are set on the alias below must be
-- forwarded by container_builder to router.target_socket.
container3_config = {
    initiator3 = {
        moduletype = "InitiatorTester";
        initiator_socket = {bind = "&router.target_socket"};
    };

    router = {
        moduletype = "router";
    };

    memory_z = {
        moduletype = "gs_memory";
        target_socket = {
            address = 0x90000000;
            size = 0x1000;
            bind = "&router.initiator_socket";
        };
    };

    sockets = {
        exported_target = "&router.target_socket";
    };
};

-- Bind targets are aliases too, whether the alias sorts before or after the one that binds to it.
alias_binding_config = {
    first = {moduletype = "InitiatorTester"};
    second = {moduletype = "InitiatorTester"};
    memory = {
        moduletype = "gs_memory";
        target_socket = {address = 0; size = 0x1000};
    };
    sockets = {
        a_source = "&first.initiator_socket";
        middle_sink = "&memory.target_socket";
        z_source = "&second.initiator_socket";
    };
};

-- Two initiator aliases are bound to a router through one bind list ("a; b;").
compound_binding_config = {
    first = {moduletype = "InitiatorTester"};
    second = {moduletype = "InitiatorTester"};
    router = {moduletype = "router"};
    memory = {
        moduletype = "gs_memory";
        target_socket = {
            address = 0xE0000000;
            size = 0x1000;
            bind = "&router.initiator_socket";
        };
    };
    sockets = {
        first_source = "&first.initiator_socket";
        second_source = "&second.initiator_socket";
    };
};

-- An alias of the container names an alias of a child that is a container_builder. This is not an alias that names
-- another alias of the same container. Whatever refers to an alias of this container (binds, and the parameters that
-- are set on the alias) is redirected twice: to the alias of the inner container_builder, and from there to its router.
nested_alias_config = {
    inner = {
        moduletype = "container_builder";
        config = container2_config;
    };
    sockets = {
        outer_in = "&inner.external_initiator_to_router";
        outer_out = "&inner.router_to_external";
    };
};

AllTests = {
    reuse_platform = {
        existing = {
            moduletype = "UnregisteredModule";
            dont_construct = true;
        };
        existing_container = {
            moduletype = "UnregisteredContainer";
            dont_construct = true;
        };
    };
    platform = {
        moduletype = "Container";

        alias_binding = {
            moduletype = "container_builder";
            config = alias_binding_config;
            a_source = {bind = "&AllTests.platform.alias_binding.middle_sink"};
            z_source = {bind = "&AllTests.platform.alias_binding.middle_sink"};
        };

        -- the entries of the list name the aliases by their full name, and relative to the top level object
        compound_binding = {
            moduletype = "container_builder";
            config = compound_binding_config;
            router = {
                target_socket = {
                    bind = "&AllTests.platform.compound_binding.first_source; &platform.compound_binding.second_source;";
                };
            };
        };

        initiator = {
            moduletype = "InitiatorTester";
            initiator_socket = {bind = "&router_main.target_socket"};
        };

        router_main = {
            moduletype = "router";
            target_socket = {
                address = 0x10000000;
                size = 0x20001000;
                relative_addresses = false;
            };
        };

        memory1 = {
            moduletype = "gs_memory";
            target_socket = {
                address = 0x10000000;
                size = 0x1000;
                bind = "&router_main.initiator_socket";
            };
        };

        memory2 = {
            moduletype = "gs_memory";
            target_socket = {
                address = 0x20000000;
                size = 0x1000;
                bind = "&router_main.initiator_socket";
            };
        };

        memory3 = {
            moduletype = "gs_memory";
            target_socket = {
                address = 0x30000000;
                size = 0x1000;
                bind = "&router_main.initiator_socket";
            };
        };

        container1 = {
            moduletype = "container_builder";
            config = container1_config;
            router_to_external = {
                bind = "&AllTests.platform.router_main.target_socket";
            };
        };

        container2 = {
            moduletype = "container_builder";
            config = container2_config;
        };

        container3 = {
            moduletype = "container_builder";
            config = container3_config;
            exported_target = {
                address = 0x90000000;
                size = 0x1000;
            };
        };

        exported_initiator = {
            moduletype = "InitiatorTester";
            initiator_socket = {bind = "&AllTests.platform.container3.exported_target"};
        };

        nested_alias = {
            moduletype = "container_builder";
            config = nested_alias_config;
            -- set on the aliases of the outer container_builder, applied to the router of the inner one
            outer_in = {
                address = 0xA0000000;
                size = 0x2000;
            };
            outer_out = {
                bind = "&AllTests.platform.router_main.target_socket";
            };
        };

        nested_alias_initiator = {
            moduletype = "InitiatorTester";
            initiator_socket = {bind = "&AllTests.platform.nested_alias.outer_in"};
        };
    };
}

for i = 1, 16 do
    local suffix = string.format("%02d", i)
    AllTests.platform["a_router_order_probe_" .. suffix] = {
        moduletype = "router_order_probe";
        initiator_socket = {bind = "&z_order_memory_" .. suffix .. ".target_socket"};
    }
    AllTests.platform["z_order_memory_" .. suffix] = {
        moduletype = "gs_memory";
        target_socket = {
            address = 0xC0000000 + i * 0x1000;
            size = 0x1000;
        };
    }
end

AllTests.platform.a_nested_router_order_probe = {
    moduletype = "nested_router_order_probe";
    ports = {
        [0] = {bind = "&z_nested_router_order_memory.target_socket"};
    };
};
AllTests.platform.z_nested_router_order_memory = {
    moduletype = "gs_memory";
    target_socket = {
        address = 0xD1000000;
        size = 0x1000;
        bind = "&router_main.initiator_socket";
    };
};
