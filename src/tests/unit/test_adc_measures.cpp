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
                                        bool do_collect_violations) {
    using namespace config::names;
    return {{kTable, table},
            {kDenialConstraint, dc},
            {kDoCollectViolations, do_collect_violations}};
}

static config::InputTable CsvTable(CSVConfig const& csv_config) {
    return std::make_shared<CSVParser>(csv_config);
}

static config::InputTable MakeTable(std::vector<std::string> columns,
                                    std::vector<model::IDatasetStream::Row> rows) {
    return std::make_shared<MockDatasetStream>("mock", std::move(columns), std::move(rows));
}

struct MeasureTestParams {
    std::string dc_string;
    config::InputTable table;
    MeasureType measure_type;
    double measure_val;
};

class TestADCMeasures : public ::testing::TestWithParam<MeasureTestParams> {};

TEST_P(TestADCMeasures, DefaultTest) {
    MeasureTestParams const& p = GetParam();
    algos::StdParamsMap params = GetParamsMap(p.table, p.dc_string, true);
    std::shared_ptr<DCVerifier> verifier = algos::CreateAndLoadAlgorithm<DCVerifier>(params);
    verifier->Execute();
    Measure m(*verifier);
    double measure_val = m.Get(p.measure_type);
    EXPECT_DOUBLE_EQ(measure_val, p.measure_val);
}

static std::string const kBaseDc =
        "!(s.State == t.State and s.Salary < t.Salary and s.FedTaxRate > t.FedTaxRate)";
static std::string const kLessDc = "!(s.A < t.A)";
static std::string const kNeqDc = "!(s.A != t.A)";

// clang-format off
INSTANTIATE_TEST_SUITE_P(
    ADCMeasuresTestSuite, TestADCMeasures, ::testing::Values(
    MeasureTestParams{kBaseDc, CsvTable(kTestDC1), MeasureType::kG1, 1.0},
    MeasureTestParams{kBaseDc, CsvTable(kTestDC4), MeasureType::kG1, 0.958677685950413},
    MeasureTestParams{kBaseDc, CsvTable(kTestDC5), MeasureType::kG1, 0.923469387755102},
    MeasureTestParams{kBaseDc, CsvTable(kTestDC1), MeasureType::kG1Norm, 1.0},
    MeasureTestParams{kBaseDc, CsvTable(kTestDC4), MeasureType::kG1Norm, 0.9545454545454545},
    MeasureTestParams{kBaseDc, CsvTable(kTestDC5), MeasureType::kG1Norm, 0.9175824175824175},
    MeasureTestParams{kBaseDc, CsvTable(kTestDC1), MeasureType::kG2, 1.0},
    MeasureTestParams{kBaseDc, CsvTable(kTestDC4), MeasureType::kG2, 0.36363636363636365},
    MeasureTestParams{kBaseDc, CsvTable(kTestDC5), MeasureType::kG2, 0.0},
    MeasureTestParams{kLessDc, MakeTable({"A"}, {{"5"}}), MeasureType::kG1, 1.0},
    MeasureTestParams{kLessDc, MakeTable({"A"}, {{"5"}}), MeasureType::kG1Norm, 1.0},
    MeasureTestParams{kLessDc, MakeTable({"A"}, {{"5"}}), MeasureType::kG2, 1.0},
    MeasureTestParams{kLessDc, MakeTable({"A"}, {{"5"}, {"5"}}), MeasureType::kG1Norm, 1.0},
    MeasureTestParams{kLessDc, MakeTable({"A", "B"}, {{"2", "0"}, {"", "3"}, {"3", "0"}}),
                      MeasureType::kG1Norm, 6.0 / 7.0},
    MeasureTestParams{kNeqDc, MakeTable({"A"}, {{"2"}, {"3"}}), MeasureType::kG2, 0.0}
    )
);
// clang-format on

}  // namespace tests
