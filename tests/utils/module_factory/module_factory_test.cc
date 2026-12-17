/*
 * Copyright (c) 2026 Qualcomm Innovation Center, Inc. All Rights Reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * Tests of QBOX_MODULE_EXPOSE, through the functions of gs::ModuleFactory::ContainerBase that use it:
 *  - the conversion of the arguments to the constructor arguments, in construct_module()
 *  - the lookup of the modules defined in the executable, in libqbox and in a library that is loaded by name
 *  - is_container_type()
 */

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <systemc>

#include <module_factory_container.h>
#include <module_factory_registry.h>

namespace {

struct mf_target : sc_core::sc_module {
    explicit mf_target(const sc_core::sc_module_name& n): sc_core::sc_module(n) {}
};

struct mf_noargs : sc_core::sc_module {
    explicit mf_noargs(const sc_core::sc_module_name& n): sc_core::sc_module(n) {}
};

struct mf_args : sc_core::sc_module {
    std::string s;
    int i;
    uint16_t u16;
    bool b;
    sc_core::sc_object* o;
    double d;
    int64_t i64;
    uint64_t u64;

    mf_args(const sc_core::sc_module_name& n, std::string s_, int i_, uint16_t u16_, bool b_, sc_core::sc_object* o_,
            double d_, int64_t i64_, uint64_t u64_)
        : sc_core::sc_module(n), s(s_), i(i_), u16(u16_), b(b_), o(o_), d(d_), i64(i64_), u64(u64_)
    {
    }
};

// reference parameters: the converted values must outlive the constructor call, which can keep the reference
struct mf_refargs : sc_core::sc_module {
    const std::string& s;
    const int& i;
    std::string& mut;

    mf_refargs(const sc_core::sc_module_name& n, const std::string& s_, const int& i_, std::string& mut_)
        : sc_core::sc_module(n), s(s_), i(i_), mut(mut_)
    {
        // read through the references while the constructor runs, like a module that keeps a copy
        copy = s_ + "/" + std::to_string(i_) + "/" + mut_;
    }

    std::string copy;
};

struct mf_container : sc_core::sc_module, gs::container_module {
    explicit mf_container(const sc_core::sc_module_name& n): sc_core::sc_module(n) {}
};

} // namespace

QBOX_MODULE_EXPOSE(mf_target)
QBOX_MODULE_EXPOSE(mf_noargs)
QBOX_MODULE_EXPOSE(mf_args, std::string, int, uint16_t, bool, sc_core::sc_object*, double, int64_t, uint64_t)
QBOX_MODULE_EXPOSE(mf_refargs, const std::string&, const int&, std::string&)
QBOX_MODULE_EXPOSE(mf_container)

namespace {

using Args = std::vector<std::string>;
using Host = gs::ModuleFactory::ContainerDeferModulesConstruct;

// The container that constructs the modules of the tests, created in sc_main. It owns them until the end of the tests.
Host* g_host = nullptr;

Host& host()
{
    return *g_host;
}

// Set a parameter of the configuration of a module, which the container reads when it constructs the module
void configure(const std::string& module, const std::string& param, const std::string& value)
{
    host().m_broker.set_preset_cci_value(std::string(host().name()) + "." + module + "." + param,
                                         cci::cci_value(value));
}

// is_container_type() reads the type in the configuration of the module
bool is_container(const std::string& type)
{
    static int n = 0;
    const std::string module = "mf_ic" + std::to_string(n++);
    configure(module, "moduletype", type);
    return host().is_container_type(module);
}

// the arguments as the container gets them from the configuration: strings are used as they are
cci::cci_value_list to_list(const Args& args)
{
    cci::cci_value_list list;
    for (const std::string& a : args) {
        list.push_back(cci::cci_value(a));
    }
    return list;
}

// the object that the "&mf_t0" arguments refer to, created from strings like by the Lua configuration
sc_core::sc_object* target()
{
    sc_core::sc_object* o = sc_core::sc_find_object("mf_t0");
    return o ? o : host().construct_module("mf_target", "mf_t0");
}

// valid arguments for mf_args, the object reference is "&mf_t0"
const Args valid_args{ "hello", "-42", "31", "true", "&mf_t0", "2.5", "-9223372036854775808", "18446744073709551615" };

void expect_valid_values(const mf_args* o)
{
    ASSERT_NE(o, nullptr);
    EXPECT_EQ(o->s, "hello");
    EXPECT_EQ(o->i, -42);
    EXPECT_EQ(o->u16, 31);
    EXPECT_TRUE(o->b);
    EXPECT_EQ(o->o, sc_core::sc_find_object("mf_t0"));
    EXPECT_DOUBLE_EQ(o->d, 2.5);
    EXPECT_EQ(o->i64, std::numeric_limits<int64_t>::min());
    EXPECT_EQ(o->u64, std::numeric_limits<uint64_t>::max());
}

// Create mf_args with argument idx replaced by val. Returns true if the creation was refused (and nothing was created)
bool refused(const std::string& name, size_t idx, const std::string& val)
{
    Args a = valid_args;
    a[idx] = val;
    bool thrown = false;
    sc_core::sc_object* o = nullptr;
    try {
        o = host().construct_module("mf_args", name.c_str(), to_list(a));
    } catch (const sc_core::sc_report&) {
        thrown = true;
    }
    EXPECT_EQ(o, nullptr) << "arg " << idx << " '" << val << "'";
    EXPECT_EQ(sc_core::sc_find_object(name.c_str()), nullptr) << "arg " << idx << " '" << val << "'";
    return thrown && !o;
}

// an SC_REPORT_ERROR throws with the default actions, make sure this is the case
class ModuleFactoryTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        sc_core::sc_report_handler::set_actions("ModuleFactory", sc_core::SC_ERROR, sc_core::SC_THROW);
    }
};

} // namespace

TEST_F(ModuleFactoryTest, static_module_without_arguments)
{
    sc_core::sc_object* o = target();
    ASSERT_NE(o, nullptr);
    EXPECT_STREQ(o->name(), "mf_t0");
    EXPECT_NE(dynamic_cast<mf_target*>(o), nullptr);

    o = host().construct_module("mf_noargs", "mf_n0");
    ASSERT_NE(o, nullptr);
    EXPECT_STREQ(o->name(), "mf_n0");
    EXPECT_NE(dynamic_cast<mf_noargs*>(o), nullptr);
}

TEST_F(ModuleFactoryTest, is_container)
{
    EXPECT_TRUE(is_container("mf_container"));
    EXPECT_FALSE(is_container("mf_target"));
    EXPECT_FALSE(is_container("mf_noargs"));
    EXPECT_FALSE(is_container("mf_args"));

    sc_core::sc_object* o = host().construct_module("mf_container", "mf_c0");
    ASSERT_NE(o, nullptr);
    EXPECT_NE(dynamic_cast<gs::container_module*>(o), nullptr);
}

TEST_F(ModuleFactoryTest, valid_arguments)
{
    ASSERT_NE(target(), nullptr);

    auto* o = dynamic_cast<mf_args*>(host().construct_module("mf_args", "mf_a0", to_list(valid_args)));
    expect_valid_values(o);

    // an object that was created from strings can be the argument of the next one
    Args a = valid_args;
    a[4] = "&mf_a0";
    a[5] = "1e3"; // exponent notation
    a[6] = "7";
    a[7] = "16";
    auto* o2 = dynamic_cast<mf_args*>(host().construct_module("mf_args", "mf_a1", to_list(a)));
    ASSERT_NE(o2, nullptr);
    EXPECT_EQ(o2->o, o);
    EXPECT_DOUBLE_EQ(o2->d, 1000.0);
    EXPECT_EQ(o2->i64, 7);
    EXPECT_EQ(o2->u64, 16u);

    // strings are used as they are, also if they look like something else
    int n = 0;
    for (const char* s : { "", "a b c", "123", "true", "&mf_t0", "\"quoted\"" }) {
        a = valid_args;
        a[0] = s;
        const std::string name = "mf_s" + std::to_string(n++);
        auto* o3 = dynamic_cast<mf_args*>(host().construct_module("mf_args", name.c_str(), to_list(a)));
        ASSERT_NE(o3, nullptr) << s;
        EXPECT_EQ(o3->s, s);
    }

    // an integer is a valid double
    a = valid_args;
    a[5] = "3";
    auto* o4 = dynamic_cast<mf_args*>(host().construct_module("mf_args", "mf_a2", to_list(a)));
    ASSERT_NE(o4, nullptr);
    EXPECT_DOUBLE_EQ(o4->d, 3.0);
}

TEST_F(ModuleFactoryTest, typed_arguments)
{
    ASSERT_NE(target(), nullptr);

    // the arguments that are not strings are converted back to a string by the container
    cci::cci_value_list a;
    a.push_back(cci::cci_value(std::string("hello")));
    a.push_back(cci::cci_value(-42));
    a.push_back(cci::cci_value(31u));
    a.push_back(cci::cci_value(true));
    a.push_back(cci::cci_value(std::string("&mf_t0")));
    a.push_back(cci::cci_value(2.5));
    a.push_back(cci::cci_value(std::numeric_limits<long long>::min()));
    a.push_back(cci::cci_value(std::numeric_limits<unsigned long long>::max()));
    expect_valid_values(dynamic_cast<mf_args*>(host().construct_module("mf_args", "mf_typed0", a)));
}

TEST_F(ModuleFactoryTest, reference_parameters)
{
    // 'const T&' and 'T&' parameters are supported: the converted values live until the constructor returned
    auto* o = dynamic_cast<mf_refargs*>(
        host().construct_module("mf_refargs", "mf_r0", to_list({ "a string that is longer than the SSO buffer", "7", "m" })));
    ASSERT_NE(o, nullptr);
    EXPECT_EQ(o->copy, "a string that is longer than the SSO buffer/7/m");

    // the conversion is checked as for the parameters by value
    EXPECT_THROW(host().construct_module("mf_refargs", "mf_r1", to_list({ "s", "x", "m" })), sc_core::sc_report);
    EXPECT_EQ(sc_core::sc_find_object("mf_r1"), nullptr);
}

TEST_F(ModuleFactoryTest, wrong_arguments)
{
    // not a number
    ASSERT_NE(target(), nullptr);
    EXPECT_TRUE(refused("mf_e0", 1, "x1"));
    EXPECT_TRUE(refused("mf_e1", 1, ""));
    EXPECT_TRUE(refused("mf_e2", 1, "\"5\""));
    EXPECT_TRUE(refused("mf_e3", 5, "1.5x"));
    // not a boolean
    EXPECT_TRUE(refused("mf_e4", 3, "yes"));
    // not an object reference
    EXPECT_TRUE(refused("mf_e5", 4, "mf_t0"));
    EXPECT_TRUE(refused("mf_e6", 4, ""));
    // the object doesn't exist (this must not terminate the process)
    EXPECT_TRUE(refused("mf_e7", 4, "&mf_does_not_exist"));
}

TEST_F(ModuleFactoryTest, wrong_number_of_arguments)
{
    for (size_t n : { size_t(0), valid_args.size() - 1, valid_args.size() + 1 }) {
        Args a(n, "1");
        std::string name = "mf_cnt" + std::to_string(n);
        EXPECT_THROW(host().construct_module("mf_args", name.c_str(), to_list(a)), sc_core::sc_report);
        EXPECT_EQ(sc_core::sc_find_object(name.c_str()), nullptr);
    }
    EXPECT_THROW(host().construct_module("mf_target", "mf_cnt_t", to_list({ "1" })), sc_core::sc_report);
    EXPECT_EQ(sc_core::sc_find_object("mf_cnt_t"), nullptr);
}

TEST_F(ModuleFactoryTest, unknown_type)
{
    // without a library in the configuration of the module, there is nowhere else to look for the type
    EXPECT_THROW(host().construct_module("mf_not_registered", "mf_u0"), sc_core::sc_report);
    EXPECT_EQ(sc_core::sc_find_object("mf_u0"), nullptr);
}

TEST_F(ModuleFactoryTest, program_and_libqbox)
{
    // the containers are defined in libqbox, mf_noargs in this executable: both are found without opening a library
    EXPECT_TRUE(is_container("Container"));
    EXPECT_TRUE(is_container("ContainerWithArgs"));
    EXPECT_TRUE(is_container("ContainerDeferModulesConstruct"));
    EXPECT_NE(host().construct_module("mf_noargs", "mf_n1"), nullptr);
}

TEST_F(ModuleFactoryTest, library_loaded_by_name)
{
    // the library is not linked to this executable
    EXPECT_THROW(host().construct_module("mf_dyn_mod", "mf_d_none", to_list({ "17" })), sc_core::sc_report);
    EXPECT_EQ(sc_core::sc_find_object("mf_d_none"), nullptr);

    // the configuration of a module can tell which library it is in
    configure("mf_d0", "dylib_path", MF_DYNLIB);
    sc_core::sc_object* o = host().construct_module("mf_dyn_mod", "mf_d0", to_list({ "17" }));
    ASSERT_NE(o, nullptr);
    EXPECT_STREQ(o->name(), "mf_d0");
    auto* attr = dynamic_cast<sc_core::sc_attribute<int>*>(o->get_attribute("value"));
    ASSERT_NE(attr, nullptr);
    EXPECT_EQ(attr->value, 17);

    // a type that was found once is known, the arguments are still checked
    EXPECT_THROW(host().construct_module("mf_dyn_mod", "mf_d1", to_list({ "x" })), sc_core::sc_report);
    EXPECT_EQ(sc_core::sc_find_object("mf_d1"), nullptr);

    // other types of the library are only found if the configuration names the library, even if it is loaded
    EXPECT_THROW(host().construct_module("mf_dyn_mod2", "mf_d2"), sc_core::sc_report);
    EXPECT_EQ(sc_core::sc_find_object("mf_d2"), nullptr);

    configure("mf_d2", "dylib_path", MF_DYNLIB);
    o = host().construct_module("mf_dyn_mod2", "mf_d2");
    ASSERT_NE(o, nullptr);
    EXPECT_STREQ(o->name(), "mf_d2");
    EXPECT_FALSE(is_container("mf_dyn_mod2"));

    // a type that is not in the library
    configure("mf_d3", "dylib_path", MF_DYNLIB);
    EXPECT_THROW(host().construct_module("mf_dyn_not_there", "mf_d3"), sc_core::sc_report);
}

int sc_main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);

    gs::ConfigurableBroker broker; // the container reads the configuration of its modules from the global broker
    Host mf_host("mf_host");
    g_host = &mf_host;
    const int ret = RUN_ALL_TESTS();
    g_host = nullptr;
    return ret;
}
