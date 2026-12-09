#include <pybind11/pybind11.h>

#include <optional>
#include <string>
#include <utility>

#include <pybind11/operators.h>
#include <pybind11/stl.h>

#include "core/algorithms/cfd/cfun/ccfd.h"
#include "core/algorithms/cfd/cfun/cfun.h"
#include "core/algorithms/cfd/fd_first/fd_first_algorithm.h"
#include "core/algorithms/cfd/model/raw_cfd.h"
#include "python_bindings/py_util/bind_primitive.h"
#include "python_bindings/py_util/table_serialization.h"
#include "python_bindings/py_util/vector_to_tuple.h"

namespace {

namespace py = pybind11;
using algos::cfd::RawCFD;

RawCFD CreateRawCFDFromTuples(py::list lhs_tuples, py::tuple rhs_tuple) {
    RawCFD::RawItems lhs;
    lhs.reserve(lhs_tuples.size());
    for (auto item : lhs_tuples) {
        py::tuple tup = py::cast<py::tuple>(item);
        if (tup.size() != 2) throw py::value_error("LHS items must be (attribute, value) tuples");
        int attr = py::cast<int>(tup[0]);
        std::optional<std::string> value;
        if (!tup[1].is_none()) value = py::cast<std::string>(tup[1]);
        lhs.emplace_back(RawCFD::RawItem{attr, value});
    }

    if (rhs_tuple.size() != 2) throw py::value_error("RHS must be an (attribute, value) tuple");

    int rhs_attr = py::cast<int>(rhs_tuple[0]);
    std::optional<std::string> rhs_value;
    if (!rhs_tuple[1].is_none()) rhs_value = py::cast<std::string>(rhs_tuple[1]);

    return RawCFD(std::move(lhs), RawCFD::RawItem{rhs_attr, rhs_value});
}

py::tuple MakeCfdTuple(algos::cfd::RawCFD const& cfd) {
    RawCFD::RawItems lhs = cfd.GetLhs();
    RawCFD::RawItem rhs = cfd.GetRhs();
    return py::make_tuple(python_bindings::VectorToTuple(lhs), py::cast(rhs));
}

}  // namespace

namespace {
py::tuple MakeTableauTuple(algos::cfd::cfun::CCFD const& cfd) {
    auto get_pattern_tuple = [](algos::cfd::cfun::Condition const& cond) {
        return py::make_tuple(python_bindings::VectorToTuple(cond.GetPattern()), cond.GetSupport());
    };
    return python_bindings::VectorToTuple(cfd.GetTableau(), std::move(get_pattern_tuple));
}

py::tuple MakeCfdTuple(algos::cfd::cfun::CCFD const& cfd) {
    auto [lhs, rhs] = cfd.GetEmbeddedFd().ToNameTuple();
    return py::make_tuple(python_bindings::VectorToTuple(lhs), std::move(rhs),
                          MakeTableauTuple(cfd), cfd.GetSupport());
}
}  // namespace

void BindFdFirst(py::module_& cfd_module) {
    using namespace algos::cfd;

    py::class_<RawCFD::RawItem>(cfd_module, "Item")
            .def(py::init<int, std::optional<std::string>>(), py::arg("attribute"),
                 py::arg("value").none(true))
            .def_property_readonly("attribute", &RawCFD::RawItem::GetAttribute)
            .def_property_readonly("value", &RawCFD::RawItem::GetValue)
            .def("__str__", &RawCFD::RawItem::ToString)
            .def("__repr__", &RawCFD::RawItem::ToString)
            .def(py::self == py::self)
            .def("__hash__",
                 [](RawCFD::RawItem const& item) {
                     return py::hash(py::make_tuple(item.GetAttribute(), item.GetValue()));
                 })
            .def(py::pickle(
                    // __getstate__
                    [](RawCFD::RawItem const& item) {
                        return py::make_tuple(item.attribute, item.value);
                    },
                    // __setstate__
                    [](py::tuple t) {
                        if (t.size() != 2) {
                            throw std::runtime_error("Invalid state for RawItem pickle!");
                        }
                        RawCFD::RawItem item;
                        item.attribute = t[0].cast<AttributeIndex>();
                        item.value = t[1].cast<std::optional<std::string>>();
                        return item;
                    }));

    py::class_<RawCFD>(cfd_module, "CFD")
            .def(py::init<>())
            .def(py::init<RawCFD::RawItems, RawCFD::RawItem>(), py::arg("lhs"), py::arg("rhs"))
            .def(py::init(&CreateRawCFDFromTuples), py::arg("lhs"), py::arg("rhs"))
            .def("__str__", &RawCFD::ToString)
            .def("__repr__", &RawCFD::ToString)
            .def_property_readonly("lhs", &RawCFD::GetLhs)
            .def_property_readonly("rhs", &RawCFD::GetRhs)
            .def_property_readonly("support", &RawCFD::GetSupport)
            .def_property_readonly("confidence", &RawCFD::GetConfidence)
            .def(py::self == py::self)
            .def("__hash__", [](RawCFD const& cfd) { return py::hash(MakeCfdTuple(cfd)); })
            .def(py::pickle(
                    // __getstate__
                    [](RawCFD const& cfd) {
                        return py::make_tuple(cfd.GetLhs(), cfd.GetRhs(), cfd.GetSupport(),
                                              cfd.GetConfidence());
                    },
                    // __setstate__
                    [](py::tuple t) {
                        if (t.size() != 4) {
                            throw std::runtime_error("Invalid state for CFD pickle!");
                        }
                        auto lhs = t[0].cast<RawCFD::RawItems>();
                        auto rhs = t[1].cast<RawCFD::RawItem>();
                        auto support = t[2].cast<unsigned int>();
                        auto confidence = t[3].cast<double>();
                        return RawCFD(std::move(lhs), std::move(rhs), support, confidence);
                    }));

    python_bindings::BindPrimitive<FDFirstAlgorithm>(cfd_module, &CFDDiscovery::GetCfds,
                                                     "CfdAlgorithm", "get_cfds", {"FDFirst"});
}

void BindCfun(pybind11::module_& cfd_module) {
    using namespace algos::cfd::cfun;
    auto cfun_module = python_bindings::BindPrimitiveNoBase<CFUN>(cfd_module, "CFUN")
                               .def("get_cfds", &CFUN::GetCFDList);

    py::class_<CCFD::Condition>(cfun_module, "Condition")
            .def(py::init([](std::vector<std::string> pattern, size_t support) {
                     return CCFD::Condition(std::move(pattern), support);
                 }),
                 py::arg("pattern"), py::arg("support"))
            .def_property_readonly("pattern", &CCFD::Condition::GetPattern)
            .def_property_readonly("support", &CCFD::Condition::GetSupport)
            .def(py::self == py::self)
            .def("__repr__",
                 [](CCFD::Condition const& condition) {
                     std::string repr = "Condition(pattern=[";
                     for (auto const& value : condition.GetPattern()) {
                         if (repr.back() != '[') {
                             repr += ", ";
                         }
                         repr += "'" + value + "'";
                     }
                     repr += "], support=";
                     repr += std::to_string(condition.GetSupport());
                     repr += ")";
                     return repr;
                 })
            .def("__hash__",
                 [](CCFD::Condition const& cond) {
                     return py::hash(py::make_tuple(
                             python_bindings::VectorToTuple(cond.GetPattern()), cond.GetSupport()));
                 })
            .def(py::pickle(
                    // __getstate__
                    [](CCFD::Condition const& cond) {
                        return py::make_tuple(python_bindings::VectorToTuple(cond.GetPattern()),
                                              cond.GetSupport());
                    },
                    // __setstate__
                    [](py::tuple t) {
                        if (t.size() != 2) {
                            throw std::runtime_error("Invalid state for Condition pickle!");
                        }

                        auto pattern = t[0].cast<std::vector<std::string>>();
                        size_t support = t[1].cast<std::size_t>();
                        return CCFD::Condition(std::move(pattern), support);
                    }));

    py::class_<CCFD>(cfun_module, "CCFD")
            .def(py::init<FD, CCFD::Tableau, std::size_t>(), py::arg("embedded_fd"),
                 py::arg("tableau"), py::arg("support"))
            .def("__str__", &CCFD::ToString)
            .def("__repr__", &CCFD::ToString)
            .def_property_readonly("embedded_fd", &CCFD::GetEmbeddedFd)
            .def_property_readonly("tableau", &CCFD::GetTableau)
            .def_property_readonly("support", &CCFD::GetSupport)
            .def("__hash__", [](CCFD const& cfd) { return py::hash(MakeCfdTuple(cfd)); })
            .def(py::self == py::self)
            .def(py::pickle(
                    // __getstate__
                    [](CCFD const& cfd) {
                        auto const& embedded_fd = cfd.GetEmbeddedFd();

                        auto schema = table_serialization::SerializeRelationalSchema(
                                embedded_fd.GetSchema().get());
                        auto lhs = table_serialization::SerializeVertical(embedded_fd.GetLhs());
                        auto rhs = table_serialization::SerializeColumn(embedded_fd.GetRhs());
                        auto embedded_fd_tuple =
                                py::make_tuple(std::move(schema), std::move(lhs), std::move(rhs));

                        return py::make_tuple(std::move(embedded_fd_tuple), MakeTableauTuple(cfd),
                                              cfd.GetSupport());
                    },
                    // __setstate__
                    [](py::tuple t) {
                        if (t.size() != 3) {
                            throw std::runtime_error("Invalid state for CCFD pickle!");
                        }

                        auto embedded_fd_tuple = t[0].cast<py::tuple>();
                        if (embedded_fd_tuple.size() != 3) {
                            throw std::runtime_error("Invalid state for embedded FD pickle!");
                        }

                        auto schema = table_serialization::DeserializeRelationalSchema(
                                embedded_fd_tuple[0].cast<py::tuple>());
                        auto lhs = table_serialization::DeserializeVertical(
                                embedded_fd_tuple[1].cast<py::tuple>(), schema.get());
                        auto rhs = table_serialization::DeserializeColumn(
                                embedded_fd_tuple[2].cast<py::tuple>(), schema.get());

                        FD embedded_fd(std::move(lhs), std::move(rhs), std::move(schema));

                        auto tableau_tuple = t[1].cast<py::tuple>();
                        CCFD::Tableau tableau;
                        tableau.reserve(tableau_tuple.size());

                        for (size_t i = 0; i < tableau_tuple.size(); ++i) {
                            auto condition_tuple = tableau_tuple[i].cast<py::tuple>();
                            if (condition_tuple.size() != 2) {
                                throw std::runtime_error("Invalid state for Condition pickle!");
                            }
                            auto pattern = condition_tuple[0].cast<std::vector<std::string>>();
                            auto support = condition_tuple[1].cast<std::size_t>();

                            tableau.emplace_back(std::move(pattern), support);
                        }

                        auto support = t[2].cast<std::size_t>();

                        return CCFD(std::move(embedded_fd), std::move(tableau), support);
                    }));
}

namespace python_bindings {

void BindCfd(py::module_& main_module) {
    auto cfd_module = main_module.def_submodule("cfd");
    BindCfun(cfd_module);
    BindFdFirst(cfd_module);
}
}  // namespace python_bindings
