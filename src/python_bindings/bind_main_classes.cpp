#include "python_bindings/bind_main_classes.h"

#include <pybind11/pybind11.h>

#include <typeindex>
#include <typeinfo>

#include <pybind11/stl.h>

#include "core/algorithms/algo_factory.h"
#include "core/algorithms/algorithm.h"
#include "core/config/exceptions.h"
#include "core/config/names.h"
#include "python_bindings/py_util/get_py_type.h"
#include "python_bindings/py_util/opt_to_py.h"
#include "python_bindings/py_util/py_to_any.h"

namespace configure_algorithm {
namespace py = pybind11;
using algos::Algorithm;
auto const kVoidIndex = std::type_index{typeid(void)};

void ConfigureAlgo(Algorithm& algorithm, py::kwargs const& kwargs) {
    using python_bindings::PyToAny;
    algos::ConfigureFromFunction(
            algorithm, [&kwargs, &algorithm](std::string_view option_name) -> boost::any {
                std::type_index type_index = algorithm.GetTypeIndex(option_name);
                assert(type_index != kVoidIndex);
                return kwargs.contains(option_name)
                               ? PyToAny(option_name, type_index, kwargs[option_name.data()])
                               : boost::any{};
            });
}
}  // namespace configure_algorithm

using namespace configure_algorithm;

namespace python_bindings {
void BindMainClasses(py::module_& main_module) {
    using namespace pybind11::literals;

    main_module.doc() =
            "A high-performance data profiling library oriented towards exploratory data analysis";

    py::register_exception<config::ConfigurationError>(main_module, "ConfigurationError",
                                                       PyExc_ValueError);

#define INTERNAL_OPTIONS_METHOD                                                    \
    "\nThis option is only expected to be used by internal development Python\n"   \
    "scripts. For normal use, you can set the algorithms' options using keyword\n" \
    "arguments of the load_data and execute methods."
    py::class_<Algorithm>(main_module, "Algorithm")
            .def(
                    "_set_option",
                    [](Algorithm& algorithm, std::string_view option_name,
                       py::handle option_value) {
                        if (option_value.is_none()) {
                            algorithm.SetOption(option_name);
                            return;
                        }
                        algorithm.SetOption(
                                option_name,
                                PyToAny(option_name, algorithm.GetTypeIndex(option_name),
                                        option_value));
                    },
                    "option_name"_a, "option_value"_a = py::none(),
                    "Set option value. Passing None means setting the default "
                    "value." INTERNAL_OPTIONS_METHOD)
            .def("_get_needed_options", &Algorithm::GetNeededOptions,
                 "Get names of options the algorithm requires to be set at the "
                 "moment." INTERNAL_OPTIONS_METHOD)
            .def(
                    "_get_option_type",
                    [](Algorithm const& algo, std::string_view option_name) {
                        auto type_index = algo.GetTypeIndex(option_name);
                        if (type_index == kVoidIndex)
                            throw config::ConfigurationError{std::string{"Option named \""} +
                                                             option_name.data() +
                                                             "\" doesn't exist!"};
                        return GetPyType(type_index);
                    },
                    "option_name"_a, "Get info about the option's type." INTERNAL_OPTIONS_METHOD)
            .def(
                    "load_data",
                    [](Algorithm& algo, py::kwargs const& kwargs) {
                        ConfigureAlgo(algo, kwargs);
                        algo.LoadData();
                    },
                    "Load data for execution")
            .def("get_possible_options", &Algorithm::GetPossibleOptions,
                 "Get names of options the algorithm may request.")
            .def("get_description", &Algorithm::GetDescription, "option_name"_a,
                 "Get description of an option.")
            .def(
                    "get_opts",
                    [](Algorithm& algorithm) {
                        auto opt_value_info = algorithm.GetOptValues();
                        std::unordered_map<std::string_view, pybind11::object> res;
                        for (auto const& [name, value_info] : opt_value_info) {
                            if (name == config::names::kTable || name == config::names::kSequence ||
                                name == config::names::kUtilitySequence) {
                                continue;
                            }
                            res[name] = OptToPy(value_info.type, value_info.value);
                        }
                        return res;
                    },
                    "Get option values represented as the closest Python type")
            .def(
                    "execute",
                    [](Algorithm& algo, py::kwargs const& kwargs) {
                        ConfigureAlgo(algo, kwargs);
                        return algo.Execute();
                    },
                    "Process data.");
#undef INTERNAL_OPTIONS_METHOD
}
}  // namespace python_bindings
