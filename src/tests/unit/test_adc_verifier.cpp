#include <memory>
#include <string>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "core/algorithms/algo_factory.h"
#include "core/algorithms/dc/adc_verifier/adc_verifier.h"
#include "core/algorithms/dc/dc_verifier/dc_verifier.h"
#include "core/algorithms/dc/measures/measure.h"
#include "core/config/names_and_descriptions.h"
#include "core/config/tabular_data/input_table_type.h"
#include "core/parser/csv_parser/csv_parser.h"
#include "tests/common/all_csv_configs.h"
#include "tests/common/mock_dataset_stream.h"

namespace tests {

using namespace algos;
using namespace algos::dc;

namespace mo = model;

static algos::StdParamsMap GetParamsMap(config::InputTable const& table, std::string const& dc,
                                        double measure_val, algos::dc::MeasureType measure_type) {
    using namespace config::names;
    return {{kTable, table},
            {kDenialConstraint, dc},
            {kError, measure_val},
            {kADCErrorMeasure, measure_type}};
}

static algos::StdParamsMap GetParamsMap(CSVConfig const& csv_config, std::string const& dc,
                                        double measure_val, algos::dc::MeasureType measure_type) {
    return GetParamsMap(std::make_shared<CSVParser>(csv_config), dc, measure_val, measure_type);
}

static config::InputTable MakeTable(std::vector<std::string> columns,
                                    std::vector<model::IDatasetStream::Row> rows) {
    return std::make_shared<MockDatasetStream>("mock", std::move(columns), std::move(rows));
}

static std::string const kBaseDc =
        "!(s.State == t.State and s.Salary < t.Salary and s.FedTaxRate > t.FedTaxRate)";

struct ADCVerifierTestParams {
    std::string dc_string;
    CSVConfig csv_config;
    MeasureType measure_type;
    double error;
    bool holds;
};

class TestADCVerifier : public ::testing::TestWithParam<ADCVerifierTestParams> {};

TEST_P(TestADCVerifier, DefaultTest) {
    ADCVerifierTestParams const& p = GetParam();
    // set measure type for algorithm
    algos::StdParamsMap params = GetParamsMap(p.csv_config, p.dc_string, p.error, p.measure_type);
    std::shared_ptr<ADCVerifier> adc_verifier = algos::CreateAndLoadAlgorithm<ADCVerifier>(params);
    adc_verifier->Execute();
    EXPECT_EQ(adc_verifier->ADCHolds(), p.holds);
}

// clang-format off
INSTANTIATE_TEST_SUITE_P(
    ADCVerifierTestSuite, TestADCVerifier, ::testing::Values(
    ADCVerifierTestParams{kBaseDc, kTestDC1, MeasureType::kG1, 0.0, true},
    ADCVerifierTestParams{kBaseDc, kTestDC4, MeasureType::kG1, 0.05, true},
    ADCVerifierTestParams{kBaseDc, kTestDC5, MeasureType::kG1, 0.07, false},
    ADCVerifierTestParams{kBaseDc, kTestDC1, MeasureType::kG1Norm, 0.0, true},
    ADCVerifierTestParams{kBaseDc, kTestDC4, MeasureType::kG1Norm, 0.04, false},
    ADCVerifierTestParams{kBaseDc, kTestDC5, MeasureType::kG1Norm, 0.08, false},
    ADCVerifierTestParams{kBaseDc, kTestDC1, MeasureType::kG2, 0.0, true},
    ADCVerifierTestParams{kBaseDc, kTestDC4, MeasureType::kG2, 0.07, false},
    ADCVerifierTestParams{kBaseDc, kTestDC5, MeasureType::kG2, 1.0, true},
    ADCVerifierTestParams{"!(t.0 > s.3)", kLineItem, MeasureType::kG1Norm, 0.49, false}
    )
);

// clang-format on

// A row with a null/empty cell in a numeric column must be skipped
TEST(TestADCVerifierBoundary, MissingCellDoesNotCrash) {
    config::InputTable table = MakeTable({"A", "B"}, {{"2", "0"}, {"", "3"}, {"3", "0"}});
    algos::StdParamsMap params = GetParamsMap(table, "!(s.A < t.A)", 0.2, MeasureType::kG1Norm);
    std::shared_ptr<ADCVerifier> adc_verifier = algos::CreateAndLoadAlgorithm<ADCVerifier>(params);
    EXPECT_NO_THROW(adc_verifier->Execute());
    EXPECT_DOUBLE_EQ(adc_verifier->GetError(), 1.0 / 7.0);
    EXPECT_TRUE(adc_verifier->ADCHolds());
}

// A failed DC parse should fail
TEST(TestADCVerifierBoundary, MalformedConstraintThrows) {
    config::InputTable table = MakeTable({"A"}, {{"2"}, {"3"}});
    algos::StdParamsMap params = GetParamsMap(table, "garbage", 0.0, MeasureType::kG1);
    std::shared_ptr<ADCVerifier> adc_verifier = algos::CreateAndLoadAlgorithm<ADCVerifier>(params);
    EXPECT_THROW(adc_verifier->Execute(), std::exception);
}

// State (violations / error) must not leak between executions of the same loaded instance
TEST(TestADCVerifierBoundary, ReloadWithDifferentConstraints) {
    config::InputTable table = MakeTable({"A"}, {{"2"}, {"3"}});
    algos::StdParamsMap params = GetParamsMap(table, "!(s.A != t.A)", 1.0, MeasureType::kG1);
    std::shared_ptr<ADCVerifier> adc_verifier = algos::CreateAndLoadAlgorithm<ADCVerifier>(params);
    adc_verifier->Execute();
    EXPECT_GT(adc_verifier->GetError(), 0.0);

    adc_verifier->SetOption(config::names::kDenialConstraint, std::string{"!(s.A == t.A)"});
    adc_verifier->SetOption(config::names::kADCErrorMeasure, MeasureType::kG1);
    adc_verifier->SetOption(config::names::kError, 1.0);
    adc_verifier->Execute();
    EXPECT_DOUBLE_EQ(adc_verifier->GetError(), 0.0);
    EXPECT_TRUE(adc_verifier->ADCHolds());
}

}  // namespace tests
