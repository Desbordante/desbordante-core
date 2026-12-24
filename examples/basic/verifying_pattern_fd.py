import textwrap
from pathlib import Path

import pandas as pd
from desbordante import pattern_fd_verification as pfd
from tabulate import tabulate

BLUE = "\033[1;46m"
YELLOW = "\033[1;33m"
CYAN = "\033[1;36m"
RESET = "\033[0m"

TABLE_PATH = Path(__file__).resolve().parents[1] / "datasets" / "licenses.csv"
LICENSE_NUMBER = 0
CITY = 1
ZIP = 2


def printlns(s):
    print(textwrap.fill(s, 80, break_on_hyphens=False))
    print()


def banner(title):
    print("=" * 80)
    print(f"{CYAN}{title}{RESET}")
    print("=" * 80)


def print_table(df, title, showindex=True):
    print(title)
    print(tabulate(df, headers="keys", tablefmt="psql", showindex=showindex))
    print()


def print_rule(df, rule):
    lhs = list(df.columns[rule.lhs_indices])
    rhs = list(df.columns[rule.rhs_indices])
    tableau = pd.DataFrame(
        [[str(pattern) for pattern in row.lhs + row.rhs] for row in rule.tableau],
        columns=lhs + rhs,
    )
    tableau.index.name = "Tableau row"
    print_table(tableau, f"Embedded FD  [{', '.join(lhs)}] -> [{', '.join(rhs)}]")


def verify(df, rule, **options):
    verifier = pfd.algorithms.Default()
    verifier.load_data(table=df)
    verifier.execute(pattern_fd=rule, **options)
    return verifier


def verdict(verifier):
    return "holds" if verifier.holds() else "does not hold"


def print_metrics(verifier):
    print(f"LHS coverage = {verifier.get_lhs_coverage()}")
    print(f"min inclusion = {verifier.get_min_pattern_inclusion()}")
    print(f"max RHS deviation = {verifier.get_max_rhs_deviation():.2%}")
    print()


def print_violations(df, rule, verifier):
    for i, highlight in enumerate(verifier.get_highlights(), start=1):
        columns = rule.lhs_indices + rule.rhs_indices
        print_table(
            df.iloc[highlight.cluster, columns],
            f"{BLUE} Cluster #{i} {RESET}  Tableau row {highlight.tableau_row}",
        )


def number_to_city(number_pattern):
    return pfd.PatternFD(
        lhs_indices=[LICENSE_NUMBER],
        rhs_indices=[CITY],
        tableau=[pfd.TableauRow([number_pattern], [pfd.Pattern.wildcard()])],
    )


def print_intro():
    banner("Verifying Pattern Functional Dependencies")
    printlns(
        "In this example, we'll explore pattern functional dependencies (Pattern FDs) "
        'as defined in the paper "Pattern Functional Dependencies for Data Cleaning" [1].'
    )
    printlns(
        "We'll cover pattern syntax, how to build patterns, and the metrics used to "
        "verify Pattern FDs. Using a dataset of business licenses, we'll explore "
        "different ways to use patterns, define and verify dependencies, interpret "
        "the results, and identify possible errors in the data."
    )


def print_pattern_definition():
    print(f"{YELLOW}>>> Definition 1 (pattern) [1].{RESET}")
    printlns(
        "A pattern is a sequence of literals and character classes that describes "
        "the format of a whole cell. A literal matches itself. A character class "
        "matches one byte from a set. Use {n}, + or * to repeat the preceding "
        "literal, class or parenthesized group."
    )
    syntax = pd.DataFrame(
        [
            ("ER", "Literal text", "ER"),
            (r"\+", "Escape + to match it literally", "+"),
            (r"\LU", "One uppercase ASCII letter", "B"),
            (r"\LL", "One lowercase ASCII letter", "b"),
            (r"\D", "One digit from 0 to 9", "8"),
            (r"\S", "One byte outside A-Z, a-z and 0-9", "-"),
            (r"\A", "Any one byte", "R"),
            (r"\D{3}", "Exactly three digits", "855"),
            (r"\LU+", "One or more uppercase letters", "BOSLIC"),
            (r"\D*", "Zero or more digits", '"" or 855'),
            ("(AB){2}", "Two repetitions of the group AB", "ABAB"),
        ],
        columns=["Fragment", "Meaning", "Example match"],
    )
    print_table(syntax, "Pattern syntax in the verifier", showindex=False)
    printlns(
        r"To match six uppercase letters followed by three digits, combine \LU{6} "
        r"and \D{3}. Four of the five license numbers match \LU{6}\D{3}."
    )


def print_ambiguity(pattern, number):
    constructor = f'pfd.Pattern(r"{pattern}")'
    general = f"{constructor}.is_ambiguous()"
    specific = f"{constructor}.is_ambiguous_for({number!r})"
    print(f"  {general.ljust(len(specific))} = {pattern.is_ambiguous()}")
    print(f"  {specific} = {pattern.is_ambiguous_for(number)}")
    print()


def print_capture_example(number, ambiguous_pattern, fixed_pattern):
    print(f"{YELLOW}>>> Ambiguous captures{RESET}")
    printlns(
        f"What if we write {ambiguous_pattern} instead of fixing the prefix length? "
        r"\LU+ matches one or more uppercase letters, and \LU* matches zero or "
        f"more. For {number}, the pattern can capture B and leave OSLIC for "
        r"\LU*, or capture all of BOSLIC and leave \LU* empty."
    )
    printlns(
        "is_ambiguous() checks whether any input can produce different captures. "
        "is_ambiguous_for(value) checks just the given value."
    )
    print_ambiguity(ambiguous_pattern, number)
    printlns(
        "By default, + and * repeat the preceding atom or group as many times "
        "as possible while allowing the rest of the pattern to match. Here that "
        f"gives BOSLIC. The fixed length in {fixed_pattern} makes the capture "
        "unambiguous."
    )
    print_ambiguity(fixed_pattern, number)


def print_definitions():
    banner("Basic definitions")
    sample = pd.DataFrame(
        [
            ("BOSTON", "ER-01", "BOSLIC855"),
            ("BOSTON", "ER-01", "BOSLIC861"),
            ("DENVER", "WR-01", "DENLIC021"),
            ("DENVER", "WR-02", "DENLIC006"),
            ("DENVER", "WR-X", "DENLC002"),
        ],
        columns=["City", "Office Code", "Licensee Number"],
        index=pd.RangeIndex(1, 6, name="#"),
    )
    print_table(sample, "Consider a dataset of five licenses from two cities.")

    def license_rule(office_pattern, number_pattern):
        return pfd.PatternFD(
            lhs_indices=[0, 1],
            rhs_indices=[2],
            tableau=[pfd.TableauRow([pfd.Pattern.wildcard(), office_pattern], [number_pattern])],
        )

    print_pattern_definition()

    print(f"{YELLOW}>>> Definition 2 (constrained pattern) [1].{RESET}")
    printlns(
        r"A constrained pattern also specifies which part of a matching value to "
        r"compare. In pfd.Pattern, mark this part (the capture) with exactly one "
        r"pair of angle brackets <...>. For BOSLIC855, <\LU{6}>\D{3} captures "
        r"BOSLIC, while \LU{6}<\D{3}> captures 855."
    )
    printlns(
        r"A capture is possible only if the entire cell matches the pattern. "
        r"In row 5, DENLC002 ends in 002, which matches \D{3}. However, the five "
        r"letters DENLC do not match \LU{6}, so neither pattern produces a capture. "
        r"A wildcard (⊥) matches and captures the entire cell."
    )
    ambiguous_pattern = pfd.Pattern(r"<\LU+>\LU*\D{3}")
    fixed_pattern = pfd.Pattern(r"<\LU{6}>\D{3}")
    print_capture_example(sample.loc[1, "Licensee Number"], ambiguous_pattern, fixed_pattern)

    print(f"{YELLOW}>>> Definition 3 (FD).{RESET}")
    printlns(
        "A functional dependency X -> Y holds if rows that agree on X (the "
        "left-hand side, or LHS) also agree on Y (the right-hand side, or RHS)."
    )
    print(f"{YELLOW}>>> Example{RESET}")
    fd = license_rule(pfd.Pattern.wildcard(), pfd.Pattern.wildcard())
    printlns(
        f"The FD [City, Office Code] -> [Licensee Number] {verdict(verify(sample, fd))}. "
        "Rows 1 and 2 have the same city (BOSTON) and office code (ER-01), "
        "but their license numbers differ (BOSLIC855 and BOSLIC861)."
    )

    print(f"{YELLOW}>>> Definition 4 (Pattern FD) [1].{RESET}")
    printlns(
        "A Pattern FD combines an embedded FD X -> Y with a table of constrained "
        "patterns called a tableau. Each tableau row applies only to records that match "
        "all its LHS patterns. The Pattern FD holds if, for every tableau row, "
        "these records match all RHS patterns and records with the same LHS "
        "captures have the same RHS captures."
    )
    printlns(
        "If all constrained parts in a tableau row are constants, we can check "
        "each record individually. Every record that matches the LHS must also "
        "match the RHS."
    )
    print(f"{YELLOW}>>> Example{RESET}")
    office_pattern = pfd.Pattern(r"<\LU{2}>-\D{2}")
    prefix_rule = license_rule(office_pattern, fixed_pattern)
    print_rule(sample, prefix_rule)
    verifier = verify(sample, prefix_rule, check_capture_ambiguity=True)
    printlns(
        r"On the LHS, ⊥ captures the entire city name. The pattern <\LU{2}>-\D{2} "
        r"requires two uppercase letters, a hyphen and two digits, and captures "
        r"only the letters. On the RHS, <\LU{6}>\D{3} captures the six-letter "
        r"license prefix."
    )
    printlns(
        "Row 5 is excluded because WR-X lacks the two digits required after the "
        "hyphen. Its license number DENLC002 fails the RHS pattern, but this "
        "does not count as a violation because the LHS did not match."
    )
    printlns(
        "Rows 1 and 2 share the LHS captures (BOSTON, ER) and the RHS capture "
        "BOSLIC. Rows 3 and 4 have different office codes, WR-01 and WR-02, "
        "but both yield (DENVER, WR) on the LHS and DENLIC on the RHS. "
        f"The Pattern FD {verdict(verifier)}."
    )
    print_metric_definitions(verifier)

    sample.loc[5, "Office Code"] = "WR-03"
    verifier = verify(sample, prefix_rule)
    printlns(
        "Now change only the office code in row 5 from WR-X to WR-03. Row 5 "
        "joins the (DENVER, WR) group, so its license number is now checked. "
        f"The Pattern FD {verdict(verifier)} because DENLC002 has only five "
        "letters before the digits. All five rows now match the LHS, and only "
        "row 5 fails the RHS. The deviation is 1 / 5 = 20%."
    )
    print_metrics(verifier)


def print_metric_definitions(verifier):
    banner("Verification metrics")
    coverage = verifier.get_lhs_coverage()
    printlns(
        "1. LHS coverage - the number of distinct data rows that match all LHS "
        "patterns of at least one tableau row. Rows 1 through 4 match both LHS "
        "patterns. Row 5 matches only the wildcard on City."
    )
    print(f"   LHS coverage = 2 + 2 = {coverage}\n")

    printlns(
        "2. Min inclusion - the smallest number of LHS matches across all tableau "
        "rows. Our tableau has just one row with four LHS matches."
    )
    print(f"   Min inclusion = min([{coverage}]) = {verifier.get_min_pattern_inclusion()}\n")

    printlns(
        "3. Max RHS deviation - the largest deviation across tableau rows. For each "
        "tableau row, the deviation is the smallest fraction of LHS matches that "
        "must be removed for the RHS to hold. All four matching records can stay. "
        "Row 5 counts toward neither the numerator nor the denominator."
    )
    print(f"   Max RHS deviation = 0 / {coverage} = {verifier.get_max_rhs_deviation():.2%}\n")


def print_verification_options():
    banner("Verification options")
    thresholds = pd.DataFrame(
        [
            ("LHS coverage >= min_pattern_fd_coverage", 1, "[1, N]"),
            ("Min inclusion >= min_pattern_inclusion", 1, "[1, N]"),
            ("Max RHS deviation <= max_rhs_deviation", 0, "[0, 1]"),
        ],
        columns=["Condition", "Default", "Valid range"],
    )
    print_table(
        thresholds, "Verification thresholds (N is the number of data rows)", showindex=False
    )
    printlns(
        "The boolean option check_capture_ambiguity defaults to False. With "
        "check_capture_ambiguity=True, the verifier checks both sides of the rule "
        "before calculating metrics. If a pattern can capture different text from "
        "the same value in its column, verification stops with a ConfigurationError."
    )


def print_dataset_description(df):
    banner("Dataset description")
    printlns(
        "For the following scenarios, we'll use licenses.csv. "
        f"Each of its {len(df)} rows describes one business license. "
        "We'll check how license numbers relate to cities and ZIP codes. "
        "Data rows, columns and tableau rows are numbered from zero."
    )
    print_table(df, "Business licenses")


def run_fd_scenario(df):
    banner("Scenario 1. Wildcards on both sides give an ordinary FD")
    printlns(
        "Does the license number determine the city? Pattern.wildcard() on both sides "
        "makes the verifier compare complete license numbers and city names."
    )
    rule = number_to_city(pfd.Pattern.wildcard())
    print_rule(df, rule)
    verifier = verify(df, rule)
    print_metrics(verifier)

    printlns(
        f"The FD {verdict(verifier)} because every license number is unique. "
        "Each group contains just one record, so this check tells us little "
        "about shared prefixes."
    )


def run_variable_scenario(df):
    banner("Scenario 2. Does the license prefix determine the city?")
    printlns(
        "We now group licenses by the six letters before the hyphen. For "
        r"BBWLHR-856, <\LU{6}>-\D{3} captures BBWLHR. The hyphen and three digits "
        "must match but stay outside the capture. The wildcard on the RHS lets "
        "each prefix have its own city. This is a variable Pattern FD."
    )
    rule = number_to_city(pfd.Pattern(r"<\LU{6}>-\D{3}"))
    print_rule(df, rule)
    verifier = verify(df, rule)
    print_metrics(verifier)

    printlns(
        "Rows 2 and 5 have only five letters and row 6 has five digits. "
        "They fail the LHS pattern, leaving nine matches. Each highlight shows "
        "the entire group involved in a conflict, including the rows that agree."
    )
    print_violations(df, rule, verifier)
    printlns(
        f"The Pattern FD {verdict(verifier)} because five BBWLHR licenses list "
        "GAITHERSBURG and one lists ROCKVILLE. At most five of these six records "
        "can agree on the city, so the minimum number of removals is 6 - 5 = 1. "
        "Across all nine LHS matches, the RHS deviation is 1 / 9 = 11.11%."
    )
    printlns(
        "If several cities tie for the highest count, keeping the records for any "
        "one of them gives the same deviation. The verifier uses that count "
        "without choosing between the tied cities."
    )

    print(f"{YELLOW}>>> Variable-length prefixes{RESET}")
    pattern = pfd.Pattern(r"<\LU+>-\D+")
    printlns(
        f"Now try {pattern} to allow one or more uppercase letters before the "
        r"hyphen and one or more digits after it. Since \LU+ cannot match the "
        "hyphen, the capture must end just before it. For BWLCC-021, the only "
        "possible capture is BWLCC."
    )
    print_ambiguity(pattern, df.iloc[2, LICENSE_NUMBER])
    variable_rule = number_to_city(pattern)
    print_rule(df, variable_rule)
    variable_verifier = verify(df, variable_rule, check_capture_ambiguity=True)
    print_metrics(variable_verifier)
    print_violations(df, variable_rule, variable_verifier)
    printlns(
        "The verifier highlights the same six BBWLHR licenses. Rows 2, 5 and 6 "
        "now match the LHS pattern. Each has a unique prefix and introduces no "
        "additional violations."
    )
    printlns(
        f"RHS deviation decreases from 1 / {verifier.get_lhs_coverage()} "
        f"({verifier.get_max_rhs_deviation():.2%}) to 1 / {variable_verifier.get_lhs_coverage()} "
        f"({variable_verifier.get_max_rhs_deviation():.2%}) because coverage increases "
        "while the original conflict remains unchanged. The Pattern FD still "
        f"{verdict(variable_verifier)}."
    )


def run_multi_rhs_scenario(df):
    banner("Scenario 3. Does the prefix determine both the city and the ZIP code?")
    printlns(
        r"Add Zip to the RHS. The wildcard captures the full city name and <\D{5}> "
        "captures all five ZIP digits. Each license prefix must now determine "
        "a single (City, Zip) pair."
    )
    rule = pfd.PatternFD(
        lhs_indices=[LICENSE_NUMBER],
        rhs_indices=[CITY, ZIP],
        tableau=[
            pfd.TableauRow(
                [pfd.Pattern(r"<\LU{6}>-\D{3}")],
                [pfd.Pattern.wildcard(), pfd.Pattern(r"<\D{5}>")],
            )
        ],
    )
    print_rule(df, rule)
    verifier = verify(df, rule)
    print_metrics(verifier)
    printlns(
        "Adding a column to the RHS leaves the LHS matches unchanged. Six BBWLHR "
        "and three CBWLCC licenses give us a coverage of 6 + 3 = 9. With one "
        "tableau row, min inclusion is also 9."
    )
    print_violations(df, rule, verifier)
    printlns(
        "For each prefix, the verifier counts how often each (City, Zip) pair "
        "occurs. The most frequent pair tells us how many rows we can keep."
    )
    printlns(
        "For BBWLHR, five rows share (GAITHERSBURG, 20878). Row 0 differs in "
        "both city and ZIP code. Removing it resolves both differences at once."
    )
    printlns(
        "For CBWLCC, all three rows list GERMANTOWN, but each has a different "
        "ZIP code. Each pair occurs once, so we can keep any one row and must "
        "remove the other two."
    )
    print("  BBWLHR    6 - 5 = 1 row to remove")
    print("  CBWLCC    3 - 1 = 2 rows to remove")
    deviation = verifier.get_max_rhs_deviation()
    print(f"  Max RHS deviation = (1 + 2) / {verifier.get_lhs_coverage()} = {deviation:.2%}\n")
    printlns(
        f"The Pattern FD {verdict(verifier)}. Adding Zip raises the deviation "
        f"from 11.11% to {deviation:.2%}. A city can have several ZIP codes, so the "
        "extra conflicts may mean the rule is too strict."
    )


def run_constant_scenario(df, rule):
    banner("Scenario 4. Check the expected prefix for each city")
    printlns(
        "Suppose GAITHERSBURG requires BBWLHR and GERMANTOWN requires CBWLCC, "
        "each followed by a hyphen and three digits. We can check both requirements "
        "in one constant Pattern FD. Each tableau row specifies a fixed RHS capture."
    )
    print_rule(df, rule)
    verifier = verify(df, rule)
    print_metrics(verifier)
    print_violations(df, rule, verifier)

    printlns(
        "Each listed city accounts for five matches. The two ROCKVILLE records fall "
        f"outside the tableau. The Pattern FD {verdict(verifier)} because rows 2 "
        "and 5 match GERMANTOWN on the LHS but their license numbers fail the "
        "RHS pattern."
    )
    print("  GAITHERSBURG    0 / 5 =  0% deviation")
    print("  GERMANTOWN      2 / 5 = 40% deviation")
    print()
    printlns(
        "The verifier takes the larger of the two deviations. Pooling both "
        "cities would give 2 / 10 = 20% and hide the higher rate in GERMANTOWN."
    )


def run_threshold_scenario(df, rule):
    banner("Scenario 5. Relax the threshold, then try a correction")
    printlns(
        "We use three thresholds to set our criteria for accepting a Pattern FD. "
        "The verifier finds violations and calculates the metrics independently "
        "of these thresholds. It then compares each metric with its threshold. "
        "holds() returns True only if all three criteria are met."
    )
    printlns(
        f"With {len(df)} data rows, min_pattern_fd_coverage and min_pattern_inclusion "
        f"can each range from 1 (the default) to {len(df)}. We'll require at least "
        "ten distinct records overall and at least five matches per tableau row. "
        "Let's vary only max_rhs_deviation and compare the results on the same data."
    )
    minimums = {"min_pattern_fd_coverage": 10, "min_pattern_inclusion": 5}
    results = []
    for limit in (0.2, 0.4):
        verifier = verify(df, rule, max_rhs_deviation=limit, **minimums)
        results.append({
            "Allowed": f"{limit:.0%}",
            "Observed": f"{verifier.get_max_rhs_deviation():.0%}",
            "holds()": verifier.holds(),
        })
    print_table(pd.DataFrame(results), "Effect of the deviation threshold", showindex=False)
    printlns(
        "Both runs find the same violations in rows 2 and 5 and report an RHS "
        "deviation of 40%. Raising the limit from 20% to 40% changes only the "
        "result of holds()."
    )
    printlns(
        "Suppose the issuer confirms that each number is missing a C. "
        "We'll edit a copy and check it with zero tolerance."
    )

    fixed = df.copy()
    fixed.loc[[2, 5], "Licensee Number"] = ["CBWLCC-021", "CBWLCC-002"]
    changes = df["Licensee Number"].compare(
        fixed["Licensee Number"], result_names=("Original", "Corrected")
    )
    print_table(changes, "Illustrative corrections")
    verifier = verify(fixed, rule, **minimums)
    print_metrics(verifier)
    printlns(f"After these corrections, the Pattern FD {verdict(verifier)} at zero tolerance.")


def print_summary():
    banner("Summary")
    printlns(
        "We've learned how to define a Pattern FD and interpret the verification "
        "results. You can now build and verify a rule on your own data."
    )
    printlns(
        "1. Choose the LHS and RHS columns. Each pattern must match the whole "
        "cell. Mark the part to compare with <...>. To check the format and "
        "capture the full value, enclose the entire pattern in angle brackets. "
        r"For example, <\D{5}> requires exactly five digits and captures all five. "
        "Use ⊥ to capture the full value without checking its format."
    )
    printlns(
        "2. Try values that should match and values that should fail. If the "
        "length is known, use {n}. If you use + or *, check for ambiguous "
        "captures with is_ambiguous() or test a specific value with "
        "is_ambiguous_for(value)."
    )
    printlns(
        "3. Build a pfd.PatternFD and call verify(df, rule) from this example. "
        "To check for ambiguous captures in your data, pass "
        "check_capture_ambiguity=True."
    )
    printlns(
        "4. Check LHS coverage and min inclusion first. Even a rule with zero "
        "RHS deviation can miss most of your data."
    )
    printlns(
        "5. Review the highlighted rows before changing the data. A conflict "
        "may reveal a data entry error or a rule that is too strict."
    )


def print_see_also():
    banner("See also")
    print("  * FD and AFD verification   examples/basic/verifying_fd_afd.py")
    print("  * CFD verification          examples/basic/verifying_cfd.py")
    print("  * CIND verification         examples/basic/verifying_cind.py")
    print()


def print_references():
    banner("References")
    printlns(
        "[1] A. Qahtan, N. Tang, M. Ouzzani, Y. Cao and M. Stonebraker. "
        "Pattern Functional Dependencies for Data Cleaning. PVLDB, 2020."
    )
    print("    https://www.vldb.org/pvldb/vol13/p684-qahtan.pdf")


def main():
    print_intro()
    print_definitions()
    print_verification_options()

    df = pd.read_csv(TABLE_PATH, dtype=str)
    df.index.name = "#"
    print_dataset_description(df)

    run_fd_scenario(df)
    run_variable_scenario(df)
    run_multi_rhs_scenario(df)

    city_to_prefix = pfd.PatternFD(
        lhs_indices=[CITY],
        rhs_indices=[LICENSE_NUMBER],
        tableau=[
            pfd.TableauRow([pfd.Pattern("<GAITHERSBURG>")], [pfd.Pattern(r"<BBWLHR>-\D{3}")]),
            pfd.TableauRow([pfd.Pattern("<GERMANTOWN>")], [pfd.Pattern(r"<CBWLCC>-\D{3}")]),
        ],
    )
    run_constant_scenario(df, city_to_prefix)
    run_threshold_scenario(df, city_to_prefix)

    print_summary()
    print_see_also()
    print_references()


if __name__ == "__main__":
    main()
