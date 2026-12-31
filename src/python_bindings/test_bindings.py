import pathlib
import tempfile
import unittest
from collections import namedtuple
from itertools import chain

import desbordante as desb

OptionContainer = namedtuple("OptionContainer", ['path', 'load_options', 'execute_options'])
FailureCaseContainer = namedtuple("FailureCaseContainer", ['path', 'options'])

TABLE_ONLY_CONTAINER = OptionContainer(
    "WDC_satellites.csv", {}, {}
)


def get_common_option_container(execute_options):
    return OptionContainer(
        "WDC_satellites.csv", {}, execute_options
    )


def get_apriori_load_container(load_options):
    return OptionContainer("TestWide.csv", load_options, {})


def check_metric_verifier_failure(dataset, options) -> bool:
    alg = desb.mfd_verification.algorithms.MetricVerifier()
    alg.load_data(table=(dataset, ",", True))
    for opt_name in options:
        alg._set_option(opt_name, options[opt_name])


ALGO_CORRECT_OPTIONS_INFO = [
    (desb.fd.algorithms.Depminer, [TABLE_ONLY_CONTAINER]),
    (desb.fd.algorithms.FUN, [TABLE_ONLY_CONTAINER]),
    (desb.fd.algorithms.FdMine, [TABLE_ONLY_CONTAINER]),
    (desb.fd.algorithms.HyFD, [TABLE_ONLY_CONTAINER]),
    (desb.fd.algorithms.EulerFD, [TABLE_ONLY_CONTAINER]),
    (desb.afd.algorithms.Pyro, [
        get_common_option_container(
            {"seed": 1, "max_lhs": 12, "threads": 5, "error": 0.015}
        ),
    ]),
    (desb.fd.algorithms.DFD, [
        get_common_option_container(
            {
                "threads": 15,
            }
        ),
    ]),
    (desb.fd.algorithms.FastFDs, [
        get_common_option_container({"max_lhs": 12, "threads": 15}),
    ]),
    (desb.afd.algorithms.Tane, [
        get_common_option_container({"max_lhs": 12, "error": 0.015}),
    ]),
    (desb.statistics.algorithms.DataStats, [
        get_common_option_container({"threads": 15}),
    ]),
    (desb.ucc.algorithms.HyUCC, [
        get_common_option_container({"threads": 15}),
    ]),
    (desb.fd.algorithms.EulerFD, [
        get_common_option_container({"custom_random_seed": 102}),
    ]),
    (desb.fd_verification.algorithms.FDVerifier, [
        get_common_option_container(
            {"lhs_indices": [1, 2, 3], "rhs_indices": [1, 2, 3]}
        ),
    ]),
    (desb.ar.algorithms.Apriori, [
        get_apriori_load_container({"input_format": "tabular", "has_tid": True}),
        get_apriori_load_container({"input_format": "tabular", "has_tid": False}),
        get_apriori_load_container(
            {"input_format": "singular", "tid_column_index": 0, "item_column_index": 2}
        ),
        OptionContainer(
            "rules-kaggle-rows.csv",
            {
                "input_format": "singular",
                "tid_column_index": 0,
                "item_column_index": 1,
            },
            {"minconf": 0.00312, "minsup": 0.2321},
        ),
    ]),
    (desb.mfd_verification.algorithms.MetricVerifier, [
        OptionContainer(
            "TestLong.csv",
            {},
            {
                "metric": "euclidean",
                "rhs_indices": [1, 2],
                "parameter": 213.213111,
                "dist_from_null_is_infinity": False,
                "metric_algorithm": "approx",
                "lhs_indices": [0, 1, 2],
            },
        ),
        OptionContainer(
            "WDC_satellites.csv",
            {},
            {
                "metric": "levenshtein",
                "rhs_indices": [1],
                "parameter": 213.213111,
                "dist_from_null_is_infinity": False,
                "metric_algorithm": "approx",
                "lhs_indices": [0, 1, 2],
            },
        ),
        OptionContainer(
            "WDC_satellites.csv",
            {},
            {
                "metric": "cosine",
                "rhs_indices": [1],
                "parameter": 213.213111,
                "dist_from_null_is_infinity": False,
                "q": 123,
                "metric_algorithm": "approx",
                "lhs_indices": [0, 1, 2],
            },
        ),
    ]),
    (desb.pac_verification.algorithms.DomainPACVerifier, [
        OptionContainer(
            "TestLong.csv",
            {
                "column_indices": [0, 1],
                "domain": desb.pac.domains.Parallelepiped(["0", "0"], ["5", "5"], [1, 1.2]),
            },
            {
                "min_epsilon": 0,
                "max_epsilon": 7,
                "min_delta": 0.8,
                "diagonal_threshold": 1e-10,
            },
        ),
        OptionContainer(
            "TestLong.csv",
            {
                "column_indices": [1],
                "domain": desb.pac.domains.CustomDomain(
                    lambda val: int(val[0]) < 7, "[-\\infty, 7]"),
            },
            {
                "max_epsilon": 7,
                "min_delta": 0.8,
            },
        )
    ]),
]

METRIC_VERIFIER_FAILURE_CASES = [
    FailureCaseContainer(
        "WDC_satellites.csv",
        {
            "metric": "euclidean",
            "rhs_indices": [1, 2],
        }
    ),

    FailureCaseContainer(
        "TestLong.csv",
        {
            "metric": "euclidean",
            "q": 123,
        }
    ),
    FailureCaseContainer(
        "TestLong.csv",
        {
            "metric": "euclidean",
            "metric_algorithm": "brute",
        }
    ),
    FailureCaseContainer(
        "TestLong.csv",
        {"metric": "levenshtein", "rhs_indices": [1, 2]}
    ),
    FailureCaseContainer("WDC_satellites.csv", {"metric": "levenshtein", "q": 123}),
    FailureCaseContainer(
        "WDC_satellites.csv",
        {
            "metric": "levenshtein",
            "metric_algorithm": "brute",
        }
    ),
    FailureCaseContainer("TestLong.csv", {"metric": "levenshtein", "rhs_indices": [1]}),
    FailureCaseContainer("TestLong.csv", {"rhs_indices": [1]}),
    FailureCaseContainer("WDC_satellites.csv", {"rhs_indices": [1, 2]}),
    FailureCaseContainer("WDC_satellites.csv", {"q": 123}),
    FailureCaseContainer("WDC_satellites.csv", {"metric_algorithm": "approx"}),
]


class TestPythonBindings(unittest.TestCase):
    def _configure_and_verify_no_extras(self, testing_algo, params):
        while option_names := testing_algo._get_needed_options():
            for option_name in option_names:
                testing_algo._set_option(option_name, params.pop(option_name, None))

        self.assertEqual(params, {})

    def _test_correct_option_setting(
        self, algo, path, separator, has_header, options: dict
    ):
        testing_algo = algo()
        self._configure_and_verify_no_extras(
                testing_algo,  {'table': (path, separator, has_header)} | options.load_options)
        testing_algo.load_data()

        self._configure_and_verify_no_extras(testing_algo, options.execute_options)

        algo_option_values = testing_algo.get_opts()
        for name, value in chain(options.execute_options.items(),
                                 options.load_options.items()):
            self.assertEqual(value, algo_option_values[name])

    def test_correct_load(self):
        for algo, option_containers in ALGO_CORRECT_OPTIONS_INFO:
            for option in option_containers:
                with self.subTest(msg=f"testing setting correct options for {algo.__name__}"):
                    self._test_correct_option_setting(
                        algo, option.path, ",", True, option
                    )

    def test_metric_verifier_failure_cases(self):
        for load in METRIC_VERIFIER_FAILURE_CASES:
            with self.subTest(msg=f"metric_verifier_load: {load}"):
                with self.assertRaises(desb.ConfigurationError):
                    check_metric_verifier_failure(load.path, load.options)



class TestMaxFEM(unittest.TestCase):
    # Sequence: event 1 three times, event 2 twice (infrequent at minsup=3),
    # window_size=1 prevents composite episodes.
    # Expected: one maximal episode [[1]] with support 3.
    _SEQUENCE = [[1], [2], [1], [2], [1]]
    _MINSUP = 3
    _WINDOW_SIZE = 1
    _EXPECTED = [([[1]], 3)]

    def _run(self, sequence_arg):
        alg = desb.fem.MaxFEM()
        alg.load_data(sequence=sequence_arg)
        alg.execute(minsup=self._MINSUP, window_size=self._WINDOW_SIZE)
        return alg.get_max_frequent_episodes()

    def test_iterable_input(self):
        result = self._run(self._SEQUENCE)
        self.assertEqual(result, self._EXPECTED)

    def test_path_input(self):
        content = "\n".join(" ".join(str(e) for e in events) for events in self._SEQUENCE)
        with tempfile.NamedTemporaryFile(mode="w", suffix=".txt", delete=False) as f:
            f.write(content)
            tmp_path = pathlib.Path(f.name)
        try:
            result = self._run(tmp_path)
            self.assertEqual(result, self._EXPECTED)
        finally:
            tmp_path.unlink()


class TestGaRfdPythonMetric(unittest.TestCase):
    _ROWS = ["a,b", "x,1", "x,1", "y,2", "y,2"]

    def _run(self, path):
        def equality(a, b):
            return 0.0 if str(a) == str(b) else 1.0

        alg = desb.rfd.algorithms.GaRfd()
        alg.load_data(table=(str(path), ",", True))
        alg.execute(
            metrics=[equality, desb.rfd.equality_metric()],
            min_similarity=[1.0],
            minconf=0.5,
            max_generations=3,
            population_size=30,
            seed=42,
        )
        rfds = alg.get_rfds()
        assert rfds, "expected RFDs on duplicated rows"
        for r in rfds:
            assert r.lhs and r.rhs
            assert len(r.lhs) == len(r.lhs_indices)
        return {(tuple(r.lhs), r.rhs) for r in rfds}

    def test_python_metric_deterministic(self):
        with tempfile.NamedTemporaryFile(mode="w", suffix=".csv", delete=False) as f:
            f.write("\n".join(self._ROWS) + "\n")
            tmp_path = pathlib.Path(f.name)
        try:
            self.assertEqual(self._run(tmp_path), self._run(tmp_path))
        finally:
            tmp_path.unlink()

class TestRfdVerifier(unittest.TestCase):
    _TABLE = (
        pathlib.Path(__file__).resolve().parents[2]
        / "examples/datasets/rfd/sample_from_GARFD_paper.csv"
    )

    def test_manually_created_rfd(self):
        rfd = desb.rfd.RFD(
            lhs_indices=[0],
            rhs_index=1,
        )

        verifier = desb.rfd_verification.algorithms.Default()
        verifier.load_data(table=(str(self._TABLE), ",", True))
        verifier.execute(
            rfd=rfd,
            metrics=[
                desb.rfd.abs_threshold_metric(1),
                desb.rfd.abs_threshold_metric(5),
                desb.rfd.equality_metric(),
            ],
            min_similarity=[1.0],
            minconf=0.8,
        )

        self.assertFalse(verifier.rfd_holds())
        self.assertAlmostEqual(verifier.get_support(), 1.0 / 3.0)
        self.assertAlmostEqual(verifier.get_confidence(), 5.0 / 7.0)
        self.assertEqual(verifier.get_violations(), [(1, 2), (5, 6)])

if __name__ == "__main__":
    unittest.main()
