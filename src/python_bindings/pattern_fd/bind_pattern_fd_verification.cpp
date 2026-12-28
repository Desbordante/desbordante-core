#include "python_bindings/pattern_fd/bind_pattern_fd_verification.h"

#include <pybind11/pybind11.h>

#include <string>
#include <utility>
#include <vector>

#include <pybind11/operators.h>
#include <pybind11/stl.h>

#include "core/algorithms/pattern_fd/model/pattern.h"
#include "core/algorithms/pattern_fd/model/pattern_fd.h"
#include "core/algorithms/pattern_fd/verifier/highlight.h"
#include "core/algorithms/pattern_fd/verifier/pattern_fd_verifier.h"
#include "python_bindings/py_util/bind_primitive.h"

namespace {
namespace py = pybind11;
}  // namespace

namespace python_bindings {
void BindPatternFDVerification(pybind11::module_& main_module) {
    using namespace algos::pattern_fd;

    auto pattern_fd_module = main_module.def_submodule("pattern_fd_verification");

    py::class_<Pattern>(pattern_fd_module, "Pattern")
            .def(py::init<std::string>(), py::arg("expression"))
            .def_static("wildcard", &Pattern::Wildcard)
            .def_property_readonly("expression", &Pattern::GetExpression)
            .def("__str__", &Pattern::ToString)
            .def("__repr__",
                 [](Pattern const& pattern) {
                     auto expr = pattern.GetExpression();
                     return expr ? py::str("Pattern({!r})").format(*expr)
                                 : py::str("Pattern.wildcard()");
                 })
            .def(py::self == py::self)
            .def("__hash__",
                 [](Pattern const& pattern) { return py::hash(py::cast(pattern.GetExpression())); })
            .def(py::pickle(
                    [](Pattern const& pattern) { return py::make_tuple(pattern.GetExpression()); },
                    [](py::tuple state) {
                        if (state.size() != 1) throw py::value_error("Invalid Pattern state");
                        return state[0].is_none() ? Pattern::Wildcard()
                                                  : Pattern(state[0].cast<std::string>());
                    }))
            .def("is_ambiguous", &Pattern::IsAmbiguous)
            .def("is_ambiguous_for", &Pattern::IsAmbiguousFor, py::arg("value"));

    py::class_<TableauRow>(pattern_fd_module, "TableauRow")
            .def(py::init<std::vector<Pattern>, std::vector<Pattern>>(), py::arg("lhs"),
                 py::arg("rhs"))
            .def("__str__", &TableauRow::ToString)
            .def("__repr__",
                 [](TableauRow const& row) {
                     return py::str("TableauRow({!r}, {!r})").format(row.lhs, row.rhs);
                 })
            .def(py::self == py::self)
            .def("__hash__",
                 [](TableauRow const& row) {
                     return py::hash(py::make_tuple(py::tuple(py::cast(row.lhs)),
                                                    py::tuple(py::cast(row.rhs))));
                 })
            .def(py::pickle([](TableauRow const& row) { return py::make_tuple(row.lhs, row.rhs); },
                            [](py::tuple state) {
                                if (state.size() != 2)
                                    throw py::value_error("Invalid TableauRow state");
                                return TableauRow{state[0].cast<std::vector<Pattern>>(),
                                                  state[1].cast<std::vector<Pattern>>()};
                            }))
            .def_readonly("lhs", &TableauRow::lhs)
            .def_readonly("rhs", &TableauRow::rhs);

    py::class_<PatternFD>(pattern_fd_module, "PatternFD")
            .def(py::init<config::IndicesType, config::IndicesType, std::vector<TableauRow>>(),
                 py::arg("lhs_indices"), py::arg("rhs_indices"), py::arg("tableau"))
            .def("__str__", &PatternFD::ToString)
            .def("__repr__",
                 [](PatternFD const& rule) {
                     return py::str("PatternFD({!r}, {!r}, {!r})")
                             .format(rule.lhs_indices, rule.rhs_indices, rule.tableau);
                 })
            .def(py::self == py::self)
            .def("__hash__",
                 [](PatternFD const& rule) {
                     return py::hash(py::make_tuple(py::tuple(py::cast(rule.lhs_indices)),
                                                    py::tuple(py::cast(rule.rhs_indices)),
                                                    py::tuple(py::cast(rule.tableau))));
                 })
            .def(py::pickle(
                    [](PatternFD const& rule) {
                        return py::make_tuple(rule.lhs_indices, rule.rhs_indices, rule.tableau);
                    },
                    [](py::tuple state) {
                        if (state.size() != 3) throw py::value_error("Invalid PatternFD state");
                        return PatternFD{state[0].cast<config::IndicesType>(),
                                         state[1].cast<config::IndicesType>(),
                                         state[2].cast<std::vector<TableauRow>>()};
                    }))
            .def_readonly("lhs_indices", &PatternFD::lhs_indices)
            .def_readonly("rhs_indices", &PatternFD::rhs_indices)
            .def_readonly("tableau", &PatternFD::tableau);

    py::class_<Highlight>(pattern_fd_module, "Highlight")
            .def_property_readonly("tableau_row", &Highlight::GetTableauRow)
            .def_property_readonly("cluster", &Highlight::GetCluster)
            .def_property_readonly("unmatched_rows", &Highlight::GetUnmatchedRows)
            .def_property_readonly("violating_groups", &Highlight::GetViolatingGroups);

    BindPrimitiveNoBase<PatternFDVerifier>(pattern_fd_module, "PatternFDVerifier")
            .def("holds", &PatternFDVerifier::Holds)
            .def("get_lhs_coverage", &PatternFDVerifier::GetLhsCoverage)
            .def("get_min_pattern_inclusion", &PatternFDVerifier::GetMinPatternInclusion)
            .def("get_max_rhs_deviation", &PatternFDVerifier::GetMaxRhsDeviation)
            .def("get_highlights", &PatternFDVerifier::GetHighlights);
}
}  // namespace python_bindings
