import csv

import desbordante


TABLE = "examples/datasets/rfd/sample_from_GARFD_paper.csv"
HEIGHT_TOLERANCE = 1
WEIGHT_TOLERANCE = 5
MIN_CONFIDENCE = 0.8


def main():
    with open(TABLE, newline="", encoding="utf-8") as table_file:
        rows = list(csv.DictReader(table_file))

    print("Input table:")
    for index, row in enumerate(rows):
        print(
            f"{index}: height={row['height_cm']} cm, "
            f"weight={row['weight_kg']} kg, shoe size={row['shoe_size_eu']}"
        )
    print()

    rfd = desbordante.rfd.RFD(
        lhs_indices=[0],
        rhs_index=1,
    )

    metrics = [
        desbordante.rfd.abs_threshold_metric(HEIGHT_TOLERANCE),
        desbordante.rfd.abs_threshold_metric(WEIGHT_TOLERANCE),
        desbordante.rfd.equality_metric(),
    ]

    verifier = desbordante.rfd_verification.algorithms.Default()
    verifier.load_data(table=(TABLE, ",", True))
    verifier.execute(
        rfd=rfd,
        metrics=metrics,
        min_similarity=[1.0],
        minconf=MIN_CONFIDENCE,
    )

    print("RFD: similar height -> similar weight")
    print(f"Maximum height difference: {HEIGHT_TOLERANCE} cm")
    print(f"Maximum weight difference: {WEIGHT_TOLERANCE} kg")
    print(f"Minimum confidence: {MIN_CONFIDENCE}")
    print(f"Holds: {verifier.rfd_holds()}")
    print(f"Support: {verifier.get_support():.3f}")
    print(f"Confidence: {verifier.get_confidence():.3f}")

    violations = verifier.get_violations()
    print(f"Violating row pairs: {violations}")
    for first_row, second_row in violations:
        print(f"\nRows {first_row} and {second_row}:")
        print(rows[first_row])
        print(rows[second_row])


if __name__ == "__main__":
    main()
