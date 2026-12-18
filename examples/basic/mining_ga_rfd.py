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
import re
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

ANSI_ESCAPE = re.compile(r"\033\[[0-9;]*m")


class AnsiStr(str): 
    def __len__(self):
        return len(ANSI_ESCAPE.sub("", self))


def visible_len(s):
    return len(AnsiStr(s))


def fill_ansi(s, width=80):
    wrapper = textwrap.TextWrapper(width=width, break_long_words=False)
    # Make textwrap measure chunks through AnsiStr.__len__.
    wrapper._split = lambda text: [
        AnsiStr(chunk) for chunk in textwrap.TextWrapper._split(wrapper, text)
    ]
    return wrapper.fill(s)


def prints(s, width=80, end="\n"):
    if ANSI_ESCAPE.search(s):
        print(fill_ansi(s, width=width), end=end)
    else:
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


def print_rfds_table(rfds, title=None, highlight=None, color=YELLOW):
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
        prefix = line[:pos] if pos != -1 else line
        max_len = max(max_len, visible_len(prefix))

    for line in raw_lines:
        pos = line.find("(conf=")
        if pos != -1:
            lhs_part = line[:pos]
            rhs_part = line[pos:]
            padding = " " * max(0, max_len + 2 - visible_len(lhs_part))
            print(lhs_part + padding + rhs_part)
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

print(f"""
  A Relaxed Functional Dependency (RFD) states that if two rows are similar on a
set of columns X, then, they are likely to be similar on another column A. Each 
column has its own distance metric and similarity threshold, which together 
determine whether values in two rows are considered equivalent. Thus, similarity 
may mean exact equality, closeness as numbers, or string similarity (e.g., based 
on edit distance).

  This differs from an exact FD, which requires exact equality, and from the
broader notion of an approximate FD, which allows violations but does not
define per-column similarity thresholds.

  Furthermore, an RFD has a minimum confidence threshold that specifies the
minimum required coverage of the rule across the rows of the original table.
Thus, an RFD's per-column similarity thresholds determine when values are
considered a match, while its minimum confidence threshold determines whether
a discovered rule is reported.

  Desbordante can discover RFDs using the GA-RFD algorithm. Since RFD
discovery is a computationally demanding task, GA-RFD uses a heuristic,
approximate approach. This means it may miss existing dependencies, depending
on the dataset and random seed. However, it will not report false positives.
Another important point is that it does not produce a minimal dependency set,
so some post-processing may be needed.

  The pattern and algorithm come from {BOLD}L. Caruccio, V. Deufemia, and G.{RESET}
Polese, 'A genetic algorithm to discover relaxed functional dependencies from""")
print("data', SEBD 2017. (", end="")
print_link("Read", "https://ceur-ws.org/Vol-2037/paper_22.pdf")
print(")")
print(f"""
{YELLOW}!?{RESET}  It is important not to confuse RFD with the broader term
'relaxed FD'. Here RFD refers to the specific pattern defined by Caruccio et
al. that combines a similarity metric for each column with a global coverage
threshold.""")
# ------------------------------------------------------------
# 2. What is an RFD?
# ------------------------------------------------------------
banner("What is an RFD?", num=2)

print(f"""
{YELLOW}2.1. Pattern definition{RESET}

  An RFD is a rule of the following form:

   X1 (S1, T1), X2 (S2, T2), ... , Xn (Sn, Tn) ->[minconf] A (Sa, Ta),

  where:

  * X = {{X1, ..., Xn}} is a set of columns that forms the left-hand side (LHS 
    or antecedent), and A is a column that forms the right-hand side (RHS or 
    consequent).
  * S1, ..., Sn, Sa are the distance metrics for columns X1, ..., Xn, A, 
    respectively.
  * T1, ..., Tn, Ta are the thresholds for columns X1, ..., Xn, A, respectively.
  * minconf is the minimum confidence threshold of the dependency.


  We say that a row pair (t1, t2) is similar over X with respect to (S, T)
if the distance between the two values, as measured by S, is less than a
user-specified threshold:

                            {ITALIC}S(t1[X], t2[X]) < T.{RESET}

  Furthermore, we say that a row pair (t1, t2) is similar over X = {{X1, ..., Xn}}
only if it is similar on every column in X:

              {ITALIC}Si(t1[Xi], t2[Xi]) < Ti, for all i in {{1, ..., n}}.{RESET}

  Informally, an RFD is a rule that says if two rows are similar on X, they are
likely to be similar on A. The minimum confidence (minconf) is a parameter 
that specifies how often those pairs must be similar on A for the rule to 
hold. Давайте сейчас разберемся как оно вычисляется.

  Informally, an RFD is a rule stating that if two rows are similar on X, they
are likely to be similar on A. The minimum confidence (minconf) is a parameter 
that specifies the proportion of such pairs that must be similar on A for the 
rule to hold. We now explain how {BOLD}`minconf`{RESET} is calculated.

{YELLOW}2.2. Confidence and support{RESET}
  Two numbers describe an RFD.

  {BOLD}Support{RESET}, denoted as supp(X), represents the ratio of tuple pairs that
are similar on all attributes in X. It characterizes the rule's coverage: the
larger it is, the more records from the table the rule captures.

  {BOLD}Confidence{RESET} is the fraction of LHS-matching pairs that also match on
the RHS: {BOLD}conf(X -> A) = supp(X UNION A) / supp(X){RESET}. It measures the
rule's reliability among the pairs covered by its LHS.

  If no pair matches X, support is 0 and GA-RFD treats the rule as vacuously
true with confidence 1. Section 8 shows why such rules can be valid FDs even
though they provide no evidence about a relationship between the columns.

  Some final remarks on RFD:
  1) Using equality metrics and setting confidence = 1.0 gives us exact FDs.
  2) Using equality metrics with confidence < 1.0 gives us AFDs.
  3) Confidence is fundamentally different from the g1 error used for
approximate FDs. GA-RFD's confidence is the ratio of row pairs that 
satisfy the LHS and RHS simultaneously to the number of row pairs that 
satisfy the RHS, whereas {BOLD}g1{RESET} counts violations among all row pairs. 
The exact relationship is worked out here: 
                         examples/advanced/fd_and_afd_via_ga_rfd.py.""")
# ------------------------------------------------------------
# 3. GA-RFD algorithm and its key parameters
# ------------------------------------------------------------
banner("GA-RFD algorithm and its key parameters", num=3)

print(f"""
  GA-RFD is a genetic algorithm: it searches for rules by evolving a population 
of candidates. Each candidate contains an LHS and a single RHS attribute. 
Its fitness is the probability of being selected to form the next generation:
candidates below minconf receive {ITALIC}fitness = confidence / minconf{RESET},
while candidates meeting minconf receive {ITALIC}fitness = 1.0{RESET}. The minconf
value is restricted to [0,1]; at 0 every candidate meets the threshold, so no
division by zero occurs.

  The main parameters you can set are:

  population_size       - number of individuals in the population
                          (default: 1024)
  max_generations       - number of evolutionary iterations (default: 32)
  crossover_probability - probability of combining two parents (in [0,1],
                          default: 1.0)
  mutation_probability  - probability of mutating a candidate (in [0,1],
                          default: 1.0)
  minconf               - minimum confidence (in [0,1], default: 1.0)
  min_similarity        - similarity threshold(s) for relaxed comparisons.
                          Pass a one-element list to use the same threshold
                          for all columns, or one value per column. Values
                          must be in [0, 1], where 1 indicates exact equality
                          (i.e., distance = 0). (default: {{1.0, 1.0, ...}})
  seed                  - seed for reproducible results (default: random)
  cache_size            - maximum number of cached support computations.
                          A larger cache uses more memory and can avoid
                          repeated computations (default: 10000)
  include_key_rfds      - report vacuous RFDs with minimal zero-support LHS
                          (support 0, confidence 1 by convention; default: True)
  metrics               - metrics used for each considered column, see below

  A few important notes about the algorithm and its parameters:
  1) The original paper sets the crossover and mutation probabilities to
{BOLD}0.85{RESET} and {BOLD}0.3{RESET}, respectively. Desbordante sets both
defaults to {BOLD}1.0{RESET}. However, you may want to adjust them for your use
case as they are not universally optimal settings.
  2) During finalization, rules are pruned as follows.

  For example, if A -> C and A,B -> C are both discovered and meet minconf,
A,B -> C is discarded as redundant. If A -> C exists but was not discovered,
A,B -> C remains: pruning is only among discovered candidates, so
completeness and a globally minimal cover are not guaranteed.

  A zero-support LHS has no matching row pairs and hence no violations, so its
confidence is set to 1 by convention. These candidates are stored separately;
IsMinimalKey keeps only those whose LHS has no zero-support proper subset.
Pass include_key_rfds=False to hide them.
  3) Since GA-RFD is a randomized algorithm, always set the {BOLD}seed{RESET} if you need
reproducible results.

{YELLOW}Setting up metrics{RESET}

  GA-RFD uses {BOLD}equality_metric(){RESET} for every column by default. To change that,
pass {BOLD}metrics=[...]{RESET} with one distance function per column, in table-column order.
A pair is similar over a column when its distance is at most 1 - min_similarity.
  For example:

  {BOLD}algo.execute(metrics=[abs_diff, abs_diff, equality], ...){RESET}

  Here we use absolute difference for the first two columns and exact equality 
for the third.""")
# ------------------------------------------------------------
# 4. Built-in distance metrics
# ------------------------------------------------------------
banner("Built-in distance metrics", num=4)

print(f"""
  Desbordante provides four built-in distance metrics. A distance of 0 means
an exact match; a larger distance means the values are less alike:

  {BOLD}abs_diff_metric(){RESET}               - numeric relative difference:
                                     |x-y| / max(|x|,|y|);
  {BOLD}abs_threshold_metric(tolerance){RESET} - numeric threshold check:
                                     0 if |x-y| <= tolerance, otherwise 1;
  {BOLD}equality_metric(){RESET}               - 0 for exactly equal values, otherwise 1;
  {BOLD}levenshtein_metric(){RESET}            - normalized edit distance for strings:
                                     edit_distance(x,y) / max(len(x), len(y)).

  You can also pass a Python function {BOLD}f(a, b) -> float{RESET} as a custom metric. It
should return a finite distance in [0, 1], where 0 means an exact match.

  Note that the miner does not support asymmetric similarity functions,
for which {ITALIC}f(a, b) != f(b, a){RESET}. Using such a function may produce
incorrect results.
Please keep this limitation in mind when defining custom attribute similarity
functions.""")
abs_diff = desbordante.rfd.abs_diff_metric()
abs_thresh = desbordante.rfd.abs_threshold_metric  # factory function
eq = desbordante.rfd.equality_metric()
lev = desbordante.rfd.levenshtein_metric()

# ------------------------------------------------------------
# 5. Dataset
# ------------------------------------------------------------
banner("Dataset", num=5)

DATA_PATH = "examples/datasets/rfd/sample_from_GARFD_paper.csv"

df = pd.read_csv(DATA_PATH, header=0)
print(f"""
  Let's move on to a practical example and try discovering RFDs. For this, we'll
need a dataset, so let's use a small dataset about shoe sizes.""")
print_table(df, title="Sample data (7 persons, 3 numeric attributes)")
print(f"""  {GREEN}Dataset description:{RESET} Each of the seven rows describes one person
using three numeric attributes:

  * {BOLD}height_cm{RESET}    — height in centimeters
  * {BOLD}weight_kg{RESET}    — weight in kilograms
  * {BOLD}shoe_size_eu{RESET} — European shoe size

  {GREEN}Hypothesis:{RESET} we assume that {ITALIC}if people have similar height and
weight, then they will also have similar shoe sizes{RESET}. We will test this
hypothesis using the GA-RFD algorithm.

  In terms of RFD, we expect to discover a dependency of the form
{GREEN}[height_cm, weight_kg] -> [shoe_size_eu]{RESET} with high confidence.""")
# ------------------------------------------------------------
# 6. Trying RFD discovery: using abs_diff and min_similarity=[0.95]
# ------------------------------------------------------------
banner("Trying RFD discovery: using abs_diff and min_similarity=[0.95]", num=6)

print(f"""
  First, let's try to mine true{YELLOW}*{RESET} RFDs in the above-mentioned table. This
means that we are interested in RFDs whose values within each column are
'similar' rather than 'equal'. Suppose that we consider values within about
{BOLD}5%{RESET} to be similar. Therefore, we need to set {BOLD}min_similarity=[0.95]{RESET}
and use {BOLD}abs_diff_metric(){RESET} for all three columns.

{YELLOW}*{RESET} The relationship between FD and RFD is discussed in a separate
example given in the references.

  According to the definition given above, a pair of tuples (t1, t2) satisfies 
the antecedent of a dependency R (X->Y) if, for each attribute Xi in X, 
1 - abs_diff(t1[Xi], t2[Xi]) >= 0.95 (or, equivalently, abs_diff(t1[Xi], 
t2[Xi]) <= 0.05). For each pair satisfying the antecedent, we evaluate RHS 
similarity in the same way. Confidence is the fraction of those pairs that 
also satisfy the consequent. R is reported when its confidence is at least 
the user-specified {BOLD}minconf (confidence >= minconf){RESET}.
""")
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
print(f"""  Let's set minconf to 0.7 and run the algorithm to discover suitable RFDs.
""")
print_rfds_table(
    rfds,
    title=f"Found {len(rfds)} RFDs with min_similarity=[0.95], minconf>=0.7",
)
print(f"""  GA-RFD finds three rules, but our candidate, {YELLOW}[height_cm, weight_kg] ->
[shoe_size_eu]{RESET}, is not among them. Six row pairs are similar on both height
and weight, and only three of those pairs also have similar shoe sizes. Its
confidence is therefore {RED}0.5{RESET}, below required {BOLD}0.7{RESET}. """)
# ------------------------------------------------------------
# 7. Exploring the Hypothesis Further: Changing the Record Selection Method
# ------------------------------------------------------------
banner("Exploring the Hypothesis Further: Changing the Record Selection Method", num=7)

print(f"""
  In the previous section, we tried to find evidence for the hypothesis that 
{ITALIC}similar height and weight may imply a similar shoe size.{RESET} Let's now use absolute 
thresholds, which let us define 'similarity' in terms of values we can interpret 
directly.

  For this we use {BOLD}abs_threshold_metric(){RESET} which returns a distance of 0 when the 
value difference is within the threshold and 1 otherwise. We set the maximum 
allowed differences to {BOLD}1 cm for height, 10 kg for weight, and 1 for shoe size{RESET}. 
Next, we set {BOLD}min_similarity=1.0{RESET} to accept precisely the pairs allowed by our 
three thresholds.

  With {BOLD}minconf=0.5{RESET}, the simpler rule {GREEN}[height_cm] -> [shoe_size_eu]{RESET}
would already qualify with confidence 0.857, and the composite rule would be
pruned as redundant. We use {BOLD}minconf=0.9{RESET} here so the simpler rule
falls below the threshold and our original composite rule remains visible.
""")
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
print(f"""  Let's rerun the algorithm with {BOLD}minconf=0.9{RESET}.
""")
print_rfds_table(
    abs_rfds,
    title="RFDs with absolute thresholds (minconf=0.9)",
    highlight={highlight_key},
    color=GREEN,
)
print(f"""  The rule {GREEN}[height_cm, weight_kg] -> [shoe_size_eu]{RESET} has
{BOLD}confidence=1.000{RESET} and {BOLD}support=0.286{RESET}. Six of the 21 row pairs meet
the height and weight thresholds, and all six also meet the shoe-size threshold.

  {GREEN}This confirms our hypothesis:{RESET} people with very similar height and
weight have almost the same shoe size.

  The support also reminds us that the conclusion covers only those six pairs.
It does not establish a general relationship or justify using the rule for
prediction without more data.

  A detailed example showing exactly how support and confidence are computed,
along with deeper considerations and limitations of the algorithm, can be found
in examples/advanced/fd_and_afd_via_ga_rfd.py.""")
# ------------------------------------------------------------
# 8. Custom metric: Jaccard on 2-grams (with typos)
# ------------------------------------------------------------
banner("Custom metric: Jaccard on 2-grams (with typos)", num=8)

JACCARD_DATA_PATH = "examples/datasets/rfd/jaccard_err_data.csv"
jaccard_df = pd.read_csv(JACCARD_DATA_PATH)
print(f"""
  You can pass any Python function with the signature {BOLD}f(a, b) -> float{RESET} to GA-RFD
as a metric. Like the built-in metrics, it must measure the {BOLD}distance{RESET} between two 
values, with 0 denoting equality. To demonstrate this, we use the Jaccard 
distance between sets of character 2-grams. It is as follows:

            {ITALIC}distance(s1, s2) = 1 - Jaccard(s1, s2){RESET}, where 

                             |grams(s1) INTERSECT grams(s2)| 
          Jaccard(s1, s2) = ---------------------------------
                               |grams(s1) UNION grams(s2)|

  This distance is robust to minor typos. For example, {ITALIC}'Le Petit Cafe'{RESET} and
{ITALIC}'La Petite Cafe'{RESET} share many 2-grams, so their Jaccard distance is close to 0.

  For this demonstration, we'll need a new dataset containing strings with some
typos:
""")
print_table(jaccard_df)
print(f"""  Let's first try to discover RFDs using exact string equality on all
columns (no Jaccard used).
""")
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

print_rfds_table(eq_rfds, title="RFDs with exact equality on all columns")
print(f"""  With exact equality, restaurant names never match because every name is
unique. Rules with restaurant in the LHS therefore have zero support. Only the
minimal-key rules {YELLOW}[restaurant] -> [cuisine]{RESET} and {YELLOW}[restaurant] -> [district]{RESET} are
reported, with vacuous confidence of {BOLD}1.0{RESET}. They are still useful since they 
are valid FDs and may show keys (e.g. restaurant), if the data is clean. 

  However, they are not very useful when the data is dirty, as they provide
little insight into fine-grained relationships between columns. 
Set {BOLD}include_key_rfds=False{RESET} to hide rules like these.

  Let's try again using fuzzy matching with Jaccard metric.
""")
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
print_rfds_table(
    jac_rfds,
    title="RFDs with Jaccard on restaurant (min_similarity=0.3)",
    highlight={highlight_key},
    color=GREEN,
)
print(f"""  Jaccard matching gives restaurant-based rules real coverage. For example,
{GREEN}[restaurant] -> [cuisine]{RESET} now has support 0.127 (7 of 55 pairs) and
confidence 0.857 (6 of those 7 pairs also match on cuisine). Exact equality
found no matching restaurant-name pairs; the 2-gram metric finds seven despite
small spelling differences.

  Support is low because very few restaurant-name pairs meet the {BOLD}0.3{RESET} 
Jaccard threshold, but confidence is well above the random baseline, so 
the rule appears to capture a genuine pattern in the data.""")
# ------------------------------------------------------------
# 9. Error detection and data cleaning with GA-RFD
# ------------------------------------------------------------
banner("Error detection and data cleaning with GA-RFD", num=9)

DIRTY_DATA_PATH = "examples/datasets/rfd/jaccard_typo_data.csv"
dirty_df = pd.read_csv(DIRTY_DATA_PATH).reset_index(drop=True)

print(f"""
  {YELLOW}Suppose the following scenario.{RESET} You receive a dataset and want
to assess its quality. You don't know whether there are errors, or where they
are, but you
have a domain rule: {ITALIC}each cuisine type should be associated with only one 
district{RESET}. Because the data may contain typos, cuisine values are compared 
using a fuzzy distance-based metric (the Jaccard distance on 2-grams). This 
leads us to working with the following RFD: {BOLD}[cuisine] -> [district]{RESET}.""")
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
    title=f"RFDs found on the dirty dataset (minconf={DISCOVERY_MINCONF})",
    highlight={TARGET_KEY},
    color=RED,
)
print(f"""  GA-RFD found the rule {BOLD}[cuisine] -> [district]{RESET} with confidence
{RED}0.75{RESET}.

  Because the confidence is not 1.0, the dataset contains tuple pairs that are
similar on the LHS but disagree on the RHS. These are candidate errors in the
RHS.
""")
# ------------------------------------------------------------
# Step 2: Extracting the violating rows
# ------------------------------------------------------------
printlns(f"{YELLOW}Step 2: Extracting the violating rows{RESET}")

violations = find_rfd_violations(
    dirty_df,
    TARGET_LHS,
    TARGET_RHS,
    jaccard_2gram,
    CUISINE_MAX_DISTANCE,
)

suspicious_rows = sorted({idx for pair in violations for idx in pair})
print(f"""  An RFD violation occurs when two rows have similar cuisine (Jaccard distance
<= 0.5), but different districts.""")
print_table(
    dirty_df.iloc[suspicious_rows],
    title="Rows participating in violations (candidate errors):",
    highlight_rows=[10, 11],
    keep_index=True,
)
print(f"""  We note that rows 9-11 participate in conflicting pairs. In this
constructed example, we know that row 9 is canonical and that rows 10 and 11
contain {ITALIC}'Middown'{RESET} and {ITALIC}'Freanch'{RESET}. The violation check only flags suspicious 
pairs; it cannot determine which value is correct, so human review is needed.
""")
# ------------------------------------------------------------
# Step 3: The cleaning procedure
# ------------------------------------------------------------
printlns(f"{YELLOW}Step 3: The cleaning procedure{RESET}")
print(f"""  Now we fix the values that the violations pointed to. For each restaurant
group we take the most frequent variant as the canonical (correct) row and fix
the remaining rows to match it, assuming that {ITALIC}typos are rare, so the majority is
right{RESET}.

  After these two fixes, rows 9-11 become identical ('Le Petit Cafe', 'French',
'Midtown'), so we keep a single copy and drop the duplicates. The result is the
cleaned dataset printed in Step 4.
""")
clean_dataset, _ = clean_and_log(
    dirty_df,
    key_col="restaurant",
    metric=jaccard_2gram,
)

# ------------------------------------------------------------
# Step 4: Mine RFDs on the clean dataset
# ------------------------------------------------------------
prints(f"{YELLOW}Step 4: Now let's mine RFDs on the cleaned dataset{RESET}")

print_table(clean_dataset, title="Cleaned dataset:")

clean_rfds = run_garfd(clean_dataset)

print_rfds_table(
    clean_rfds,
    title=f"RFDs found on the cleaned dataset (minconf={DISCOVERY_MINCONF})",
    highlight={TARGET_KEY},
    color=GREEN,
)
print(f"""  On the cleaned dataset, the rule {BOLD}[cuisine] -> [district]{RESET} has
confidence {GREEN}1.00{RESET}.

  {GREEN}Conclusion.{RESET} The confidence of [cuisine] -> [district] changed from
{RED}0.75{RESET} on the dirty dataset to {GREEN}1.00{RESET} on the clean dataset. This shows how the
discovered RFDs differ between dirty and clean data, and how GA-RFD can help
identify candidate inconsistencies.

  {GREEN}Note:{RESET} If errors are common, majority-rule cleaning can choose the
wrong canonical value, and confidence can remain misleadingly high. Treat
violations as candidates for inspection and experiment with the similarity
thresholds when necessary.""")
# ------------------------------------------------------------
# 10. A note on reproducibility
# ------------------------------------------------------------
banner("A note on reproducibility", num=10)

print(f"""
  GA-RFD uses randomness for initialization and evolution. To get the same
results across runs, always set the seed parameter: {BOLD}algo.execute(seed=42){RESET}.
Without a fixed seed, two runs with the same parameters may return slightly
different sets of RFDs.""")
# ------------------------------------------------------------
# Conclusion
# ------------------------------------------------------------
banner("Conclusion")

print(f"""
  In this example we have demonstrated how to discover RFDs and studied 
the impact of adjusting the similarity thresholds in {BOLD}min_similarity{RESET} and the 
confidence {BOLD}minconf{RESET}. Choosing the right metric makes a big difference: 
{BOLD}equality{RESET} gives strict comparisons, while {BOLD}absolute difference{RESET} and {BOLD}Jaccard{RESET} 
distance on character {BOLD}2-grams{RESET} can also match values that are close or 
slightly different.

  We also showed how to define a custom metric using Python functions and how 
to use RFDs for error detection. A possible workflow is to mine RFDs on clean 
data first, then use them to score new records. If two records are similar on 
the left-hand side but differ on the right-hand side, that may point to a 
problem.

  GA-RFD is a genetic algorithm. Larger populations and more generations can 
improve result quality but cost more time and still do not guarantee 
completeness. Use a fixed seed when you need reproducible experiments.

  Now that you have seen the basics, you are ready to try GA-RFD on your own
dataset. You can also explore the other FD/AFD examples. If exact FD and 
AFD discovery interests you, those examples are a good place to start before 
moving on to {BOLD}examples/advanced/fd_and_afd_via_ga_rfd.py{RESET}, which explains how 
to configure the GA-RFD algorithm for this.""")
# ------------------------------------------------------------
# See also
# ------------------------------------------------------------
banner("See also")

print(f"""
  Related patterns in Desbordante:
  * FD mining                -  examples/basic/mining_fd.py
  * AFD mining               -  examples/basic/mining_afd.py
  * MFD verifying            -  examples/basic/verifying_mfd.py
  * MD mining                -  examples/basic/mining_md.py
  * Mining FD/AFD via GA-RFD -  examples/advanced/fd_and_afd_via_ga_rfd.py""")
