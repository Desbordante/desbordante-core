#include "python_bindings/rfd/bind_rfd_verification.h"

#include <pybind11/pybind11.h>

#include <pybind11/stl.h>

#include "core/algorithms/rfd/rfd_verifier/rfd_verifier.h"
#include "python_bindings/py_util/bind_primitive.h"

namespace {

namespace py = pybind11;

}  // namespace

namespace python_bindings {

void BindRFDVerification(py::module_& main_module) {
    using algos::rfd::RFDVerifier;

    auto rfd_verification_module = main_module.def_submodule("rfd_verification");

    BindPrimitiveNoBase<RFDVerifier>(rfd_verification_module, "RFDVerifier")
            .def("rfd_holds", &RFDVerifier::Holds)
            .def("get_support", &RFDVerifier::GetSupport)
            .def("get_confidence", &RFDVerifier::GetConfidence)
            .def("get_violations", &RFDVerifier::GetViolations);

    main_module.attr("rfd_verification") = rfd_verification_module;
}

}  // namespace python_bindings