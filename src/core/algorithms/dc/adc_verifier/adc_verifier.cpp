#include "core/algorithms/dc/adc_verifier/adc_verifier.h"

#include <ranges>

#include <boost/algorithm/string.hpp>

#include "core/algorithms/algo_factory.h"
#include "core/config/error/option.h"
#include "core/config/error_measure/option.h"
#include "core/config/names_and_descriptions.h"
#include "core/config/option.h"
#include "core/config/option_using.h"

namespace algos {

void ADCVerifier::LoadDataInternal() {
    // Set only csv config for DCVerifier because other options are not available yet here
    verifier_ = CreateAndLoadAlgorithm<DCVerifier>({{config::names::kTable, input_table_}});
}

void ADCVerifier::RegisterOptions() {
    DESBORDANTE_OPTION_USING;

    RegisterOption(Option<std::string>(&dc_string_, kDenialConstraint, kDDenialConstraint, ""));
    RegisterOption(config::kTableOpt(&input_table_));
    RegisterOption(config::kADCErrorMeasureOpt(&measure_type_));
    RegisterOption(config::kErrorOpt(&error_threshold_));
}

void ADCVerifier::MakeExecuteOptsAvailable() {
    MakeOptionsAvailable({config::names::kDenialConstraint});
    MakeOptionsAvailable({config::names::kADCErrorMeasure});
    MakeOptionsAvailable({config::names::kError});
}

void ADCVerifier::ExecuteInternal() {
    verifier_->SetOption(config::names::kDoCollectViolations, true);
    verifier_->SetOption(config::names::kDenialConstraint, dc_string_);

    verifier_->Execute();

    dc::Measure measure(*verifier_);
    error_ = 1 - measure.Get(measure_type_);
}

ADCVerifier::ADCVerifier() : Algorithm() {
    using namespace config::names;

    RegisterOptions();
    MakeOptionsAvailable({config::names::kTable});
};

}  // namespace algos