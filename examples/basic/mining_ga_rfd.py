"""
Example: Discovering Relaxed Functional Dependencies with GA-RFD
================================================================

In this example we demonstrate the GA-RFD algorithm from Desbordante,
a genetic algorithm for mining Relaxed Functional Dependencies (RFDs)
from tabular data.

The algorithm is based on the paper:
  L. Caruccio, V. Deufemia, G. Polese.
  "A genetic algorithm to discover relaxed functional dependencies from data".
  SEBD 2017, Symposium on Advanced Database Systems.

The example shows how to find relaxed dependencies using different similarity metrics.
We also show how to define custom metrics and how to use RFDs for error
detection.
"""

import desbordante
import pandas as pd
from tabulate import tabulate
import textwrap

# ------------------------------------------------------------
# Styling utilities
# ------------------------------------------------------------
YELLOW = "\033[1;33m"
CYAN = "\033[1;36m"
GREEN = "\033[1;32m"
RED = "\033[1;31m"
BLUE = "\033[1;34m"
BOLD = "\033[1m"
ITALIC = "\033[3m"
RESET = "\033[0m"


def prints(s, width=80, end="\n"):
    print(textwrap.fill(s, width=width), end=end)


def printlns(s, width=80):
    prints(s, width)
    print()


def banner(title, num=None):
    prefix = f"{num}. " if num is not None else ""
    print("\n" + "=" * 80)
    print(f"{CYAN}{prefix}{title}{RESET}")
    print("=" * 80)


def print_table(df, title=None, show_index=True, highlight_rows=None, keep_index=False):
    if title:
        print(f"\n{YELLOW}{title}{RESET}")
    if show_index:
        if keep_index:
            display_df = df.copy()
            display_df.index = display_df.index + 1
        else:
            display_df = df.reset_index(drop=True)
            display_df.index += 1
        display_df.index.name = "#"
    else:
        display_df = df

    table_str = tabulate(
        display_df, headers="keys", tablefmt="psql", showindex=show_index
    )

    lines = table_str.split("\n")

    for line in lines:
        if highlight_rows and line.startswith("|"):
            idx_field = line.split("|")[1].strip()
            if idx_field.isdigit() and int(idx_field) in highlight_rows:
                print(f"{BLUE}{line}{RESET}")
                continue
        print(line)
    print()


def make_rfd_key(lhs_list, rhs):
    return (tuple(lhs_list), rhs)


def print_rfds_table(rfds, col_names, title=None, highlight=None, color=YELLOW):
    if title:
        print(f"{YELLOW}{title}{RESET}")
    if not rfds:
        print("   (none)\n")
        return

    if highlight is None:
        highlight = set()

    raw_lines = []
    for idx, rfd in enumerate(sorted(rfds, key=lambda r: (r.rhs, r.lhs)), start=1):
        lhs_str = ", ".join(rfd.lhs) if rfd.lhs else "()"
        line = f"[{lhs_str}] -> [{rfd.rhs}]  (conf={rfd.confidence:.3f}, supp={rfd.support:.3f})"
        numbered_line = f"{idx:>2}. {line}"
        if (tuple(rfd.lhs), rfd.rhs) in highlight:
            raw_lines.append(f"{color}" + numbered_line + f"{RESET}")
        else:
            raw_lines.append(numbered_line)

    max_len = 0
    for line in raw_lines:
        pos = line.find("(conf=")
        if pos != -1:
            max_len = max(max_len, pos)
        else:
            max_len = max(max_len, len(line))

    for line in raw_lines:
        pos = line.find("(conf=")
        if pos != -1:
            lhs_part = line[:pos]
            rhs_part = line[pos:]
            padded = lhs_part.ljust(max_len + 2) + rhs_part
            print(padded)
        else:
            print(line)
    print()


def print_link(text, url, end=""):
    osc8_start = f"\033]8;;{url}\a"
    osc8_end = "\033]8;;\a"
    print(f"{osc8_start}{text}{osc8_end}", end=end)


# ------------------------------------------------------------
# 1. Introduction
# ------------------------------------------------------------
banner("Introduction", num=1)

printlns(
    "  A Relaxed Functional Dependency (RFD) says that when two rows are similar "
    + "on a set of columns X, they are usually similar on another column A. Each "
    + "column has its own distance metric and similarity threshold, so 'similar' "
    + "can mean exactly equal, numerically close, or similar after a small typo."
)
printlns(
    "  This differs from an exact FD, which requires equality, and from the broader "
    + "notion of an approximate FD, which allows violations but does not necessarily "
    + "define per-column similarity. The min_similarity and minconf parameters "
    + "control when values match and when a discovered rule is reported."
)
prints(
    f"  The pattern and algorithm come from {BOLD}L. Caruccio, V. Deufemia, and "
    + "G. Polese, 'A genetic algorithm to discover relaxed functional dependencies "
    + f"from data', SEBD 2017{RESET}.",
    end=" ",
)
print("(", end="")
print_link("Read", "https://ceur-ws.org/Vol-2037/paper_22.pdf")
print(")", end="")
print("\n")

printlns(
    f"{YELLOW}!?{RESET}  It is important not to confuse RFD with the broader term 'approximate FD'. "
    + "Here RFD refers to a concrete pattern defined by Caruccio et al. that "
    + "combines a similarity metric for each column with a global coverage threshold."
)

# ------------------------------------------------------------
# 2. What is an RFD?
# ------------------------------------------------------------
banner("What is an RFD?", num=2)

print(f"{YELLOW}2.1. Pattern definition{RESET}")
printlns(
    "An RFD has the form X -> A, where X is a set of columns (the left-hand side, "
    "or LHS) and A is one column (the right-hand side, or RHS)."
)
printlns(
    "For each column, we choose a distance metric and a minimum similarity. A row "
    "pair matches X only when it is similar on every column in X. The minconf "
    "parameter then specifies how often those pairs must also match on A for the "
    "rule to be reported."
)
prints("Informally, the dependency means:")
printlns(
    f"  {ITALIC}'If two rows are similar on X, they are likely to be similar on A.'{RESET}"
)
prints("* Using equality metrics and setting confidence = 1.0 gives us exact FDs.")
printlns("* Lowering confidence gives us AFDs.")

print(f"{YELLOW}2.2. Confidence and support{RESET}")
printlns("Two numbers describe an RFD.")
printlns(
    f"  {BOLD}Support{RESET}, denoted as supp(X), represents the ratio of tuple pairs that are "
    + "similar on all attributes in X. It characterizes the rule's coverage: the "
    + "larger it is, the more records from the table the rule captures."
)
printlns(
    f"  {BOLD}Confidence{RESET} is the fraction of LHS-matching pairs that also match on "
    + f"the RHS: {BOLD}conf(X -> A) = supp(X UNION A) / supp(X){RESET}. It measures "
    + "the rule's reliability among the pairs covered by its LHS."
)
printlns(
    "  If no pair matches X, support is 0 and GA-RFD treats the rule as vacuously "
    + "true with confidence 1. Section 8 shows why such rules can be valid FDs even "
    + "though they provide no evidence about a relationship between the columns."
)
printlns(
    "  Confidence is not the same as the g1 error used for approximate FDs. GA-RFD "
    + "uses confidence-based fitness, whereas g1 counts violations among all row "
    + "pairs. The exact relationship is worked out in "
    + "examples/advanced/fd_and_afd_via_ga_rfd.py."
)

# ------------------------------------------------------------
# 3. Dataset
# ------------------------------------------------------------
banner("Dataset", num=3)

DATA_PATH = "examples/datasets/rfd/sample_from_GARFD_paper.csv"
COL_NAMES = ["height_cm", "weight_kg", "shoe_size_eu"]

df = pd.read_csv(DATA_PATH, header=0)
print_table(df, title="Sample data (7 persons, 3 numeric attributes)")

printlns(
    f"  {GREEN}Dataset description:{RESET} Each of the seven rows describes one person "
    + "using three numeric attributes:"
)
prints(f"  * {BOLD}height_cm{RESET}    — height in centimeters")
prints(f"  * {BOLD}weight_kg{RESET}    — weight in kilograms")
prints(f"  * {BOLD}shoe_size_eu{RESET} — European shoe size")
print()

printlns(
    f"  {GREEN}Hypothesis:{RESET} we assume that "
    + f"{ITALIC}if people have similar height and weight, then they will also "
    + f"have similar shoe sizes{RESET}. "
    + "We will test this hypothesis using the GA-RFD algorithm."
)
printlns(
    "  In terms of RFD, we expect to discover a dependency of the form "
    + f"{GREEN}[height_cm, weight_kg] -> [shoe_size_eu]{RESET} with high confidence. "
)

# ------------------------------------------------------------
# 4. GA-RFD algorithm and key parameters
# ------------------------------------------------------------
banner("GA-RFD algorithm and key parameters", num=4)

printlns(
    "  GA-RFD searches for rules by evolving a population of candidates. Each "
    + "candidate contains an LHS and one RHS attribute. Its fitness is based on "
    + "confidence: when minconf is positive, candidates below minconf receive "
    + f"{ITALIC}fitness = confidence / minconf{RESET}, while candidates meeting "
    + f"minconf receive {ITALIC}fitness = 1.0{RESET}"
)
prints("The main parameters you can set:")
print("""
  population_size       - number of individuals we will accamulate (default 1024)
  max_generations       - number of evolutionary iterations (default 32)
  crossover_probability - probability of combining two parents (in [0,1],
                          default 1.0)
  mutation_probability  - probability of mutating a candidate (in [0,1],
                          default 1.0)
  minconf               - minimum confidence (in [0,1], default 1.0)
  min_similarity        - similarity threshold(s) for relaxed comparisons.
                          Pass a one-element list to use the same value for all
                          columns, or one value per column. Values must be in
                          [0,1], where 1 means total equality (or distance = 0). (default {1.0, 1.0, ...})
  seed                  - seed for reproducible results (default: random)
  cache_size            - maximum number of cached support computations. A larger
                          cache uses more memory and can avoid repeated work
                          (default 10000)
  include_key_rfds      - report vacuous RFDs determined by minimal keys
                          (support 0, confidence 1; default True)
""")
printlns(
    f"{GREEN}Note:{RESET} The paper experiments with crossover/mutation probabilities "
    + "0.85/0.3; Desbordante defaults to 1.0/1.0. These are starting points, not "
    + "universally optimal settings."
)
printlns(
    "  When two discovered candidates have the same RHS, the algorithm can discard "
    + "the one with the larger LHS if a proper-subset LHS also meets minconf. Since "
    + "GA-RFD is heuristic and prunes among discovered candidates, the result may "
    + "be incomplete and need not form a globally minimal cover. Vacuous rules whose "
    + "LHS is a minimal key are reported by default; pass "
    + f"{BOLD}include_key_rfds=False{RESET} to hide them."
)
printlns(
    f"  Because GA-RFD uses randomness, always set the {BOLD}seed{RESET} if you need "
    + "reproducible results."
)

print(f"{YELLOW}Setting up metrics{RESET}")
printlns(
    "  GA-RFD uses equality_metric() for every column by default. To change that, "
    + "pass metrics=[...] with one distance function per column, in table-column "
    + "order. A pair is similar on a column when its distance is at most "
    + "1 - min_similarity. For example:"
)
printlns(
    "  " + f"{BOLD}algo.execute(metrics=[abs_diff, abs_diff, equality], ...){RESET}"
)
printlns(
    "  This uses absolute difference for the first two columns and exact equality "
    + "for the third."
)

# ------------------------------------------------------------
# 5. Built-in distance metrics
# ------------------------------------------------------------
banner("Built-in distance metrics", num=5)

print(f"""
Desbordante provides four built-in distance metrics. A distance of 0 means an exact
match; a larger distance means the values are less alike:

  {BOLD}abs_diff_metric(){RESET}               - numeric relative difference:
                                     |x-y| / max(|x|,|y|);
  {BOLD}abs_threshold_metric(tolerance){RESET} - numeric threshold check:
                                     0 if |x-y| <= tolerance, otherwise 1;
  {BOLD}equality_metric(){RESET}               - 0 for exactly equal values, otherwise 1;
  {BOLD}levenshtein_metric(){RESET}            - normalized edit distance for strings:
                                     edit_distance(x,y) / max(len(x), len(y)).

You can also pass a Python function f(a, b) -> float as a custom metric. It
should return a finite distance in [0, 1], where 0 means an exact match.
""")
abs_diff = desbordante.rfd.abs_diff_metric()
abs_thresh = desbordante.rfd.abs_threshold_metric  # factory function
eq = desbordante.rfd.equality_metric()
lev = desbordante.rfd.levenshtein_metric()

# ------------------------------------------------------------
# 6. Relaxed FDs with abs_diff metric
# ------------------------------------------------------------
banner("Trying RFD discovery: using abs_diff and min_similarity=[0.95]", num=6)

printlns(
    f"{YELLOW}Explanation:{RESET} Let's try to mine true[{YELLOW}*{RESET}] RFDs in the above-mentioned "
    + "table. This means that we are interested in RFDs whose values within each column are "
    + "'similar' rather than 'equal'. Suppose that we consider values within about "
    + f"{BOLD}5%{RESET} to be similar. Therefore, we need to set "
    + f"{BOLD}min_similarity=[0.95]{RESET} and use abs_diff_metric() "
    + "for all three columns."
)
printlns(
    f"{YELLOW}*{RESET} The relationship between FD and RFD is discussed in a separate example given "
    + "in the references."
)

printlns(
    "  Thus, a tuple pair (t1,t2) satisfies the antecedent of a dependency R (X->Y) "
    + "if, for each attribute A IN X, 1 - abs_diff(t1[A], t2[A]) >= 0.95 "
    + "(equivalently, abs_diff(t1[A], t2[A]) <= 0.05). For each pair satisfying "
    + "the antecedent, we evaluate RHS similarity in the same way. Confidence is the "
    + "fraction of those pairs that also satisfy the succedent. R is reported when "
    + "its confidence is at least the user-specified minconf (confidence >= minconf)."
)

print_table(df)
algo_rfd = desbordante.rfd.algorithms.GaRfd()
algo_rfd.load_data(table=(DATA_PATH, ",", True))
algo_rfd.execute(
    metrics=[abs_diff, abs_diff, abs_diff],
    min_similarity=[0.95],
    minconf=0.7,
    max_generations=500,
    seed=42,
)
rfds = algo_rfd.get_rfds()

highlight_key = make_rfd_key(["height_cm", "weight_kg"], "shoe_size_eu")
printlns("Let's run the algorithm to discover suitable RFDs.")
print_rfds_table(
    rfds,
    COL_NAMES,
    title=f"Found {len(rfds)} RFDs with min_similarity=[0.95], minconf>=0.7",
)

printlns(
    "  GA-RFD finds three rules, but our candidate, "
    + f"{YELLOW}[height_cm, weight_kg] -> [shoe_size_eu]{RESET}, is not one of them. "
    + "Six row pairs are similar on both height and weight, and only three of those "
    + f"pairs also have similar shoe sizes. Its confidence is therefore {RED}0.5{RESET}, "
    + f"below {BOLD}minconf=0.7{RESET}. In the next section, we express the hypothesis "
    + "with concrete absolute thresholds instead."
)

# ------------------------------------------------------------
# 7. Verifying hypothesis
# ------------------------------------------------------------
banner("Verifying hypothesis", num=7)

printlns(
    f"  {GREEN}Recall our hypothesis from Section 3:{RESET} Similar height and weight "
    + "may imply a similar shoe size. The absolute-threshold metric lets us state "
    + "what 'similar' means in units we can inspect directly."
)
printlns(
    f"  {YELLOW}We choose these maximum differences:{RESET} "
    + f"{BOLD}height <= 1 cm, weight <= 10 kg, and shoe size <= 1{RESET}. "
    + "abs_threshold_metric() returns distance 0 inside a threshold and 1 outside it. "
    + "Setting min_similarity=1.0 therefore accepts precisely the pairs allowed by "
    + "our three thresholds."
)

printlns(
    "  With minconf=0.5, the simpler rule [height_cm] -> [shoe_size_eu] would "
    + "already qualify with confidence 0.857, and the composite rule would be "
    + "pruned as redundant. We use minconf=0.9 here so the simpler rule falls "
    + "below the threshold and our original composite rule remains visible."
)

print_table(df)
algo_abs = desbordante.rfd.algorithms.GaRfd()
algo_abs.load_data(table=(DATA_PATH, ",", True))
algo_abs.execute(
    metrics=[abs_thresh(1.0), abs_thresh(10.0), abs_thresh(1.0)],
    min_similarity=[1.0],
    minconf=0.9,
    max_generations=500,
    seed=42,
)
abs_rfds = algo_abs.get_rfds()

highlight_key = make_rfd_key(["height_cm", "weight_kg"], "shoe_size_eu")
printlns("Let's rerun the algorithm with minconf=0.9.")
print_rfds_table(
    abs_rfds,
    COL_NAMES,
    title="RFDs with absolute thresholds (minconf=0.9)",
    highlight={highlight_key},
    color=GREEN,
)

printlns(
    f"  The rule {GREEN}[height_cm, weight_kg] -> [shoe_size_eu]{RESET} has "
    + f"{BOLD}confidence=1.000{RESET} and {BOLD}support=0.286{RESET}. Six of the "
    + "21 row pairs meet the height and weight thresholds, and all six also meet "
    + "the shoe-size threshold."
)
printlns(
    f"  {GREEN}This confirms our hypothesis:{RESET} people with very similar height and "
    + "weight have almost the same shoe size."
)
printlns(
    "  The support also reminds us that the conclusion covers only those six pairs. "
    + "It does not establish a general relationship or justify using the rule for "
    + "prediction without more data."
)

prints(
    "  A detailed example showing exactly how support and confidence are computed,"
    + " along with deeper considerations and limitations of the algorithm, can be "
    + "found in examples/advanced/fd_and_afd_via_ga_rfd.py."
)

# ------------------------------------------------------------
# 8. Custom metric: Jaccard on 2-grams (string data with typos)
# ------------------------------------------------------------
banner("Custom metric: Jaccard on 2-grams (with typos)", num=8)

printlns(
    "You can pass any Python function f(a,b)->float as a metric. "
    + "Like the built-in metrics, it must describe the "
    + f"{BOLD}distance{RESET} between two values (0 = equal). "
    + "To demonstrate it, we use the Jaccard distance on sets of character 2-grams."
)
printlns(
    "  distance(s1, s2) = 1 - Jaccard(s1, s2), where "
    + "Jaccard(s1, s2) = |grams(s1) INTERSECT grams(s2)| / |grams(s1) UNION grams(s2)|"
)
prints(
    f"This is robust to small typos: for example, {ITALIC}'Le Petit Cafe'{RESET} and "
    + f"{ITALIC}'La Petite Cafe'{RESET} "
    + "share many 2-grams, so their Jaccard distance is close to 0."
)

JACCARD_DATA_PATH = "examples/datasets/rfd/jaccard_err_data.csv"
COL_NAMES_STR = ["restaurant", "cuisine", "district"]
jaccard_df = pd.read_csv(JACCARD_DATA_PATH)
print_table(jaccard_df, title="String dataset with a typo:")


def jaccard_2gram(a, b) -> float:
    def ngrams(s, n=2):
        s = str(s).lower()
        return {s[i : i + n] for i in range(max(1, len(s) - n + 1))}

    set_a, set_b = ngrams(a), ngrams(b)
    if not set_a and not set_b:
        return 0.0
    return 1.0 - len(set_a & set_b) / len(set_a | set_b)


algo = desbordante.rfd.algorithms.GaRfd()
algo.load_data(table=(JACCARD_DATA_PATH, ",", True))
algo.execute(
    metrics=[eq, eq, eq],
    min_similarity=[1.0],
    minconf=0.0001,
    max_generations=150,
    population_size=2000,
    seed=42,
)
eq_rfds = algo.get_rfds()

printlns(
    "Let's first try to discover RFDs using exact string equality on all "
    + "columns (no Jaccard used)."
)
print_rfds_table(
    eq_rfds, COL_NAMES_STR, title="RFDs with exact equality on all columns"
)
printlns(
    "  With exact equality, restaurant names never match because every name is "
    + "unique. Rules with restaurant in the LHS therefore have zero support. Only "
    + "the minimal-key rules [restaurant] -> [cuisine] and "
    + "[restaurant] -> [district] are reported, with vacuous confidence 1.0. They "
    + "are valid FDs because restaurant is a key, but they provide no evidence "
    + "about a relationship between the columns. Set include_key_rfds=False to "
    + "hide rules like these."
)

algo.execute(
    metrics=[jaccard_2gram, eq, eq],
    min_similarity=[0.3],
    minconf=0.0001,
    max_generations=150,
    population_size=2000,
    seed=42,
)
jac_rfds = algo.get_rfds()

highlight_key = make_rfd_key(["restaurant"], "cuisine")
printlns("Let's try again using fuzzy matching with Jaccard metric.")
print_rfds_table(
    jac_rfds,
    COL_NAMES_STR,
    title="RFDs with Jaccard on restaurant (min_similarity=0.3)",
    highlight={highlight_key},
    color=GREEN,
)

printlns(
    "  Jaccard matching gives restaurant-based rules real coverage. For example, "
    + f"{GREEN}[restaurant] -> [cuisine]{RESET} now has support 0.127 (7 of 55 "
    + "pairs) and confidence 0.857 (6 of those 7 pairs also match on cuisine). "
    + "Exact equality found no matching restaurant-name pairs; the 2-gram metric "
    + "finds seven despite small spelling differences."
)
printlns(
    f"  Support is low because very few restaurant-name pairs reach the "
    + f"{BOLD}0.3{RESET} Jaccard threshold, "
    + "but confidence is well above random, indicating a real signal."
)

# ------------------------------------------------------------
# 9. Error detection and data cleaning with GA-RFD
# ------------------------------------------------------------
banner("Error detection and data cleaning with GA-RFD", num=9)

DIRTY_DATA_PATH = "examples/datasets/rfd/jaccard_typo_data.csv"
dirty_df = pd.read_csv(DIRTY_DATA_PATH).reset_index(drop=True)

prints(
    f"{YELLOW}Scenario:{RESET} You receive a dataset and want to assess its "
    + "quality. You don't know whether there are errors, or where they are, "
    + f"but you have a domain rule: {ITALIC}each cuisine type should be associated with "
    + f"only one district.{RESET} "
    + "Because the data may contain typos, cuisine values are compared using "
    + "a fuzzy distance-based metric (the Jaccard distance on 2-grams). This leads us to working with the following RFD: "
    + f"{BOLD}[cuisine] -> [district]{RESET}."
)

print_table(dirty_df, title="Dirty dataset:", highlight_rows=[10, 11])

TARGET_LHS = ["cuisine"]
TARGET_RHS = "district"
RFD_TEXT = f"[{', '.join(TARGET_LHS)}] -> [{TARGET_RHS}]"
TARGET_KEY = make_rfd_key(TARGET_LHS, TARGET_RHS)

DISCOVERY_MINCONF = 0.01

# ------------------------------------------------------------
# Maximum allowed distances used by GA-RFD.
#
# Column order is:
#   1. restaurant
#   2. cuisine
#   3. district
#
# The Jaccard-based custom metric measures the distance between
# values, so min_similarity is expressed through it as
#   min_similarity = 1 - maximum allowed distance.
#
# We relax the cuisine constraint to catch typos such as:
#   French vs Freanch
# ------------------------------------------------------------
RESTAURANT_MAX_DISTANCE = 0.7
CUISINE_MAX_DISTANCE = 0.5
DISTRICT_MAX_DISTANCE = 0.0

MIN_SIMILARITY = [
    1.0 - RESTAURANT_MAX_DISTANCE,
    1.0 - CUISINE_MAX_DISTANCE,
    1.0 - DISTRICT_MAX_DISTANCE,
]


def run_garfd(table):
    algo = desbordante.rfd.algorithms.GaRfd()
    if isinstance(table, str):
        algo.load_data(table=(table, ",", True))
    else:
        algo.load_data(table=table)
    algo.execute(
        metrics=[jaccard_2gram, jaccard_2gram, eq],
        min_similarity=MIN_SIMILARITY,
        minconf=DISCOVERY_MINCONF,
        max_generations=500,
        population_size=2000,
        seed=42,
    )
    return algo.get_rfds()


def get_rfd_by_key(rfds, key):
    for rfd in rfds:
        if (tuple(rfd.lhs), rfd.rhs) == key:
            return rfd
    return None


# TODO: change to verifier when it becomes available
def find_rfd_violations(df, lhs_cols, rhs_col, lhs_metric, lhs_max_distance):
    """
    Finds tuple pairs that are similar on the LHS but differ on the RHS.
    These pairs violate the RFD lhs_cols -> rhs_col.

    lhs_metric measures the distance between LHS values (0 = equal), so
    values are considered similar when the distance is <= lhs_max_distance.
    """
    violations = []
    lhs_col = lhs_cols[0]

    for i in range(len(df)):
        for j in range(i + 1, len(df)):
            val_i = str(df.iloc[i][lhs_col])
            val_j = str(df.iloc[j][lhs_col])

            if lhs_metric(val_i, val_j) <= lhs_max_distance:
                if df.iloc[i][rhs_col] != df.iloc[j][rhs_col]:
                    violations.append((i, j))

    return violations


def clean_and_log(dirty_df, key_col, metric, max_distance=0.5):
    """
    Performs the cleaning procedure and returns (clean_df, log_df).

    Rows are grouped by the key column (e.g. restaurant name); for each group
    the most frequent value in every column is taken as the canonical
    (correct) value, and rows that deviate from it are fixed. This encodes the
    usual assumption of data cleaning: typos are rare, so the majority variant
    is right.

    log_df contains one entry per corrected value and uses the same 1-based
    row numbering as the dirty dataset printed in the overview, so the
    corrections can be verified manually.
    """
    clean_rows = []
    log = []

    for _, group in dirty_df.groupby(dirty_df[key_col].str.lower(), sort=False):
        canonical = group.mode(dropna=False).iloc[0]
        clean_rows.append(canonical)

        for idx, row in group.iterrows():
            for col in dirty_df.columns:
                old_val, new_val = row[col], canonical[col]
                if old_val != new_val:
                    correction = (
                        "likely typo"
                        if metric(str(old_val), str(new_val)) <= max_distance
                        else "value differs from the canonical row"
                    )
                    log.append(
                        {
                            "row": idx + 1,
                            "column": col,
                            "old_value": old_val,
                            "new_value": new_val,
                            "correction": correction,
                        }
                    )

    clean_df = pd.DataFrame(clean_rows).reset_index(drop=True)
    return clean_df, pd.DataFrame(log)


# ------------------------------------------------------------
# Step 1: First, let's mine RFDs on the dirty dataset
# ------------------------------------------------------------
printlns(f"{YELLOW}Step 1: First, let's mine RFDs on the dirty dataset{RESET}")

dirty_rfds = run_garfd(DIRTY_DATA_PATH)

print_rfds_table(
    dirty_rfds,
    COL_NAMES_STR,
    title=f"RFDs found on the dirty dataset (minconf={DISCOVERY_MINCONF})",
    highlight={TARGET_KEY},
    color=RED,
)

dirty_target = get_rfd_by_key(dirty_rfds, TARGET_KEY)
dirty_conf = dirty_target.confidence if dirty_target else 0.0

printlns(
    f"  GA-RFD found the rule {BOLD}{RFD_TEXT}{RESET} with confidence "
    + f"{RED}{dirty_conf:.2f}{RESET}."
)

if dirty_conf < 1.0:
    printlns(
        "  Because the confidence is not 1.0, the dataset contains tuple pairs "
        + "that are similar on the LHS but disagree on the RHS. These are "
        + "candidate errors in the RHS."
    )
else:
    printlns("  The expected rule holds perfectly on this dataset.")


# ------------------------------------------------------------
# Step 2: Extract violating rows from the dirty dataset
# ------------------------------------------------------------
printlns(f"{YELLOW}Step 2: Extracting the violating rows{RESET}")

prints(
    f"  An RFD violation occurs when two rows have similar cuisine "
    + f"(Jaccard distance <= {CUISINE_MAX_DISTANCE}), but different districts."
)

violations = find_rfd_violations(
    dirty_df,
    TARGET_LHS,
    TARGET_RHS,
    jaccard_2gram,
    CUISINE_MAX_DISTANCE,
)

if violations:
    suspicious_rows = sorted({idx for pair in violations for idx in pair})

    print_table(
        dirty_df.iloc[suspicious_rows],
        title="Rows participating in violations (candidate errors):",
        highlight_rows=[10, 11],
        keep_index=True,
    )

    printlns(
        f"{GREEN}Observation:{RESET} Rows 9-11 participate in conflicting pairs. "
        + "In this constructed example, we know that row 9 is canonical and that "
        + "rows 10 and 11 contain 'Middown' and 'Freanch'. The violation check "
        + "only flags suspicious pairs; it cannot decide which value is correct."
    )

else:
    printlns("  No violations found.")


# ------------------------------------------------------------
# Step 3: Cleaning procedure
# ------------------------------------------------------------
printlns(f"{YELLOW}Step 3: The cleaning procedure{RESET}")

printlns(
    "  Now we fix the values that the violations pointed to. "
    + "For each restaurant group we take the most frequent variant as the "
    + "canonical (correct) row and fix the remaining rows to match it, assuming "
    + "that typos are rare, so the majority is right. "
)

clean_dataset, _ = clean_and_log(
    dirty_df,
    key_col="restaurant",
    metric=jaccard_2gram,
)

printlns(
    "  After these two fixes, rows 9-11 become identical "
    + "('Le Petit Cafe', 'French', 'Midtown'), so we keep a single copy and "
    + "drop the duplicates. The result is the cleaned dataset printed in Step 4."
)


# ------------------------------------------------------------
# Step 4: Mine RFDs on the clean dataset
# ------------------------------------------------------------
prints(f"{YELLOW}Step 4: Now let's mine RFDs on the cleaned dataset{RESET}")

print_table(clean_dataset, title="Cleaned dataset:")

clean_rfds = run_garfd(clean_dataset)

print_rfds_table(
    clean_rfds,
    COL_NAMES_STR,
    title=f"RFDs found on the cleaned dataset (minconf={DISCOVERY_MINCONF})",
    highlight={TARGET_KEY},
    color=GREEN,
)

clean_target = get_rfd_by_key(clean_rfds, TARGET_KEY)
clean_conf = clean_target.confidence if clean_target else 0.0

printlns(
    f"  On the cleaned dataset, the rule {BOLD}{RFD_TEXT}{RESET} has confidence "
    + f"{GREEN}{clean_conf:.2f}{RESET}."
)
printlns(
    f"{GREEN}Conclusion:{RESET} The confidence of {RFD_TEXT} changed from "
    + f"{dirty_conf:.2f} on the dirty dataset to {clean_conf:.2f} on the clean dataset. "
    + "This shows how the discovered RFDs differ between dirty and clean data, "
    + "and how GA-RFD can help identify candidate inconsistencies."
)
printlns(
    f"{GREEN}Note:{RESET} If errors are common, majority-rule cleaning can choose "
    + "the wrong canonical value, and confidence can remain misleadingly high. "
    + "Treat violations as candidates for inspection and experiment with the "
    + "similarity thresholds when necessary."
)

# ------------------------------------------------------------
# 10. Reproducibility note
# ------------------------------------------------------------
banner("A note on reproducibility", num=10)
printlns(
    "  GA-RFD uses randomness for initialization and evolution. To get the "
    + "same results across runs, always set the seed parameter: "
    + "algo.execute(seed=42). Without a fixed seed, two runs with the "
    + "same parameters may return slightly different sets of RFDs."
)

# ------------------------------------------------------------
banner("Summary")

printlns(
    "  We have seen how to discover RFDs by adjusting the "
    + "similarity thresholds in min_similarity and the confidence minconf. "
    + "The choice of metric is crucial: equality gives strict "
    + "comparisons, while absolute difference and Jaccard on character 2-grams "
    + "allow fuzzy matching."
)
printlns(
    "  We also demonstrated how to define a custom metric using Python functions "
    + "and how to use RFDs for error detection. In practice, you would mine RFDs "
    + "on clean data, then score new records: a large distance on the right-hand side "
    + "despite a small distance on the left-hand side flags potential issues."
)
printlns(
    "  GA-RFD is heuristic. Larger populations and more generations can improve "
    + "exploration but cost more time and still do not guarantee completeness. "
    + "Use a fixed seed when you need reproducible experiments."
)
printlns(
    "  The next step is to familiarize yourself with the advanced example, where you"
    + "will learn how to configure the algorithm for exact FD and AFD discovery: "
    + f"{BOLD}examples/advanced/fd_and_afd_via_ga_rfd.py{RESET}. Before that, we recommend looking "
    + "through the other FD/AFD examples."
)


# ------------------------------------------------------------
banner("See also")

print("Related patterns in Desbordante:")
print("  * FD mining                -  examples/basic/mining_fd.py")
print("  * AFD mining               -  examples/basic/mining_afd.py")
print("  * MFD verifying            -  examples/basic/verifying_mfd.py")
print("  * MD mining                -  examples/basic/mining_md.py")
print("  * Mining FD/AFD via GA-RFD -  examples/advanced/fd_and_afd_via_ga_rfd.py")
print()

print(f"\n{GREEN}Next: try GA-RFD on your own dataset!{RESET}\n")
