#include <pybind11/pybind11.h>

#include <filesystem>
#include <initializer_list>

#include "python_bindings/ac/bind_ac.h"
#include "python_bindings/afd_metric/bind_afd_metric_calculation.h"
#include "python_bindings/ar/bind_ar.h"
#include "python_bindings/ar/bind_ar_verification.h"
#include "python_bindings/bind_main_classes.h"
#include "python_bindings/cfd/bind_cfd.h"
#include "python_bindings/cfd/bind_cfd_verification.h"
#include "python_bindings/cind/bind_cind.h"
#include "python_bindings/cind/bind_cind_verification.h"
#include "python_bindings/data/bind_data_types.h"
#include "python_bindings/dc/bind_dc_verification.h"
#include "python_bindings/dc/bind_fastadc.h"
#include "python_bindings/dd/bind_dd_verification.h"
#include "python_bindings/dd/bind_split.h"
#include "python_bindings/dynamic/bind_dynamic_fd_verification.h"
#include "python_bindings/fd/bind_afd.h"
#include "python_bindings/fd/bind_fd.h"
#include "python_bindings/fd/bind_fd_verification.h"
#include "python_bindings/fem/bind_fem.h"
#include "python_bindings/gdd/bind_gdd_verification.h"
#include "python_bindings/gfd/bind_gfd.h"
#include "python_bindings/gfd/bind_gfd_verification.h"
#include "python_bindings/gspan/bind_gspan.h"
#include "python_bindings/ind/bind_ind.h"
#include "python_bindings/ind/bind_ind_verification.h"
#include "python_bindings/md/bind_md.h"
#include "python_bindings/md/bind_md_verification.h"
#include "python_bindings/mfd/bind_mfd_verification.h"
#include "python_bindings/nar/bind_nar.h"
#include "python_bindings/nd/bind_nd.h"
#include "python_bindings/nd/bind_nd_verification.h"
#include "python_bindings/od/bind_od.h"
#include "python_bindings/od/bind_od_verification.h"
#include "python_bindings/pac/bind_pac.h"
#include "python_bindings/pac/bind_pac_verification.h"
#include "python_bindings/pfd/bind_pfd_verification.h"
#include "python_bindings/py_util/logging.h"
#include "python_bindings/py_util/py_custom_metrics.h"
#include "python_bindings/rfd/bind_ga_rfd.h"
#include "python_bindings/rfd/bind_rfd_verification.h"
#include "python_bindings/sd/bind_sd_verification.h"
#include "python_bindings/sfd/bind_sfd.h"
#include "python_bindings/statistics/bind_statistics.h"
#include "python_bindings/ucc/bind_ucc.h"
#include "python_bindings/ucc/bind_ucc_verification.h"

namespace python_bindings {

PYBIND11_MODULE(desbordante, module, pybind11::mod_gil_not_used()) {
    using namespace pybind11::literals;
    for (auto bind_func : {BindMainClasses,
                           BindDataTypes,
                           BindCustomMetrics,
                           BindLogging,
                           BindFd,
                           BindAfd,
                           BindCfd,
                           BindAr,
                           BindUcc,
                           BindAc,
                           BindOd,
                           BindNd,
                           BindFem,
                           BindFdVerification,
                           BindMfdVerification,
                           BindNar,
                           BindUccVerification,
                           BindStatistics,
                           BindInd,
                           BindIndVerification,
                           BindCind,
                           BindCindVerification,
                           BindGfdVerification,
                           BindGddVerification,
                           BindSplit,
                           BindDynamicFdVerification,
                           BindNdVerification,
                           BindSDVerification,
                           BindSFD,
                           BindMd,
                           BindMDVerification,
                           BindDCVerification,
                           BindPfdVerification,
                           BindARVerification,
                           BindFastADC,
                           BindGfd,
                           BindGSpan,
                           BindCFDVerification,
                           BindDDVerification,
                           BindAODVerification,
                           BindAfdMetricCalculation,
                           BindPAC,
                           BindPACVerification,
                           BindGaRfd,
                           BindRFDVerification}) {
        bind_func(module);
    }
}

}  // namespace python_bindings
