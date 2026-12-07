"""Fetch Map-Matching results from the aSTEP database and run MapMatchBench compare().

Build the module first (see README), then for example:
    DB_PASSWORD=postgres python compare_db.py --dataset porto_test --noisy-dataset porto_test_noisy \
        --noise 30 --interval 15
"""
import argparse
import os
from itertools import groupby

import psycopg

import mapmatchbench as mmb

RESULTS_SQL = (
    "SELECT taxi_id, trajectory_id, road_points, execution_time_ms, preprocessing_time_ms, observation_count "
    "FROM map_matching.matched_trajectories WHERE dataset = %s AND algorithm = %s"
)
# Beijing road_points are [[edge_fid, ...], ...] (see the trajectory_lines view in the Database repo).
BEIJING_TRUTH_SQL = "SELECT taxi_id, trajectory_id, road_points FROM trajectories WHERE dataset = %s"
# Porto stores one matched edge per GPS point; Map-Matching saves these trips as taxi_id '0'.
PORTO_TRUTH_SQL = (
    "SELECT '0', trip_id::text, array_agg(matched_edge_id ORDER BY point_no) "
    "FROM diffmm_porto.gps_points WHERE split = %s GROUP BY trip_id"
)


def fetch_results(cursor, dataset: str, algorithm: str) -> tuple[dict, float]:
    """Returns {(taxi_id, trajectory_id): (route, execution_ms, observations)} and the summed preprocessing time."""
    cursor.execute(RESULTS_SQL, (dataset, algorithm))
    results, preprocessing, skipped = {}, 0.0, 0
    for taxi_id, trajectory_id, route, execution_ms, preprocessing_ms, observations in cursor:
        preprocessing += preprocessing_ms or 0.0
        if execution_ms is None or observations is None:
            skipped += 1  # matched before Map-Matching stored timings
            continue
        results[(taxi_id, trajectory_id)] = (route or [], execution_ms, observations)  # route is NULL when failed
    if skipped:
        print(f"{algorithm} on {dataset}: skipped {skipped} rows without timings")
    if not results:
        raise SystemExit(f"No results for algorithm '{algorithm}' on dataset '{dataset}'.")
    return results, preprocessing


def fetch_ground_truth(cursor, dataset: str) -> dict:
    if dataset.startswith("porto_"):
        cursor.execute(PORTO_TRUTH_SQL, (dataset.removeprefix("porto_"),))
        rows = ((taxi, trip, edges) for taxi, trip, edges in cursor)
    else:
        cursor.execute(BEIJING_TRUTH_SQL, (dataset,))
        rows = ((taxi, trip, [point[0] for point in points or []]) for taxi, trip, points in cursor)
    # Collapse repeated consecutive edges so the truth is a route like the matched cpath.
    return {(taxi, trip): [edge for edge, _ in groupby(edges)] for taxi, trip, edges in rows}


def to_algorithm_results(name: str, results: dict, ids: dict, preprocessing: float) -> list:
    out = []
    for key, trajectory_id in ids.items():
        route, execution_ms, observations = results[key]
        result = mmb.algorithm_result()
        result.algorithm_name = name
        result.trajectory_id = trajectory_id
        result.matched_route = route
        result.execution_time = execution_ms
        result.preprocessing_time = 0.0
        result.observation_count = observations
        out.append(result)
    # Run-level cost: compare() sums it, so put it on one trip to keep it when trips are filtered out.
    out[0].preprocessing_time = preprocessing
    return out


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--dataset", required=True, help="Baseline dataset, e.g. traj_valid or porto_test.")
    parser.add_argument("--noisy-dataset", required=True, help="Dataset with the same trips plus GPS noise.")
    parser.add_argument("--algorithm-1", default="fmm", choices=("fmm", "stmatch"))
    parser.add_argument("--algorithm-2", default="stmatch", choices=("fmm", "stmatch"))
    parser.add_argument("--noise", type=float, required=True, help="GPS noise of --noisy-dataset, in metres.")
    parser.add_argument("--interval", type=float, required=True, help="GPS sampling interval, in seconds.")
    args = parser.parse_args()

    password = os.environ.get("DB_PASSWORD")
    if password is None:
        raise SystemExit("Environment variable DB_PASSWORD is not set.")

    # Same variables and defaults as Map-Matching's repositories/config.py.
    with psycopg.connect(
        host=os.environ.get("DB_HOST", "localhost"),
        port=int(os.environ.get("DB_PORT", "5432")),
        dbname=os.environ.get("DB_NAME", "data"),
        user=os.environ.get("DB_USER", "postgres"),
        password=password,
    ) as connection, connection.cursor() as cursor:
        runs = [
            (args.algorithm_1, *fetch_results(cursor, args.dataset, args.algorithm_1)),
            (args.algorithm_2, *fetch_results(cursor, args.dataset, args.algorithm_2)),
            (args.algorithm_1, *fetch_results(cursor, args.noisy_dataset, args.algorithm_1)),
            (args.algorithm_2, *fetch_results(cursor, args.noisy_dataset, args.algorithm_2)),
        ]
        truth = fetch_ground_truth(cursor, args.dataset)

    # compare() needs the same trips in all four runs, each with a non-empty ground truth.
    keys = set.intersection(*(set(results) for _, results, _ in runs), {key for key, route in truth.items() if route})
    if not keys:
        raise SystemExit("No trips are present in all four runs with a ground truth route.")
    print(f"Comparing {len(keys)} trips (dropped {max(len(results) for _, results, _ in runs) - len(keys)} not in every run)")

    # MapMatchBench uses int trajectory ids; the database key is (taxi_id, trajectory_id) text.
    ids = {key: index for index, key in enumerate(sorted(keys))}
    result_1, result_2, result_1_noisy, result_2_noisy = (
        to_algorithm_results(name, results, ids, preprocessing) for name, results, preprocessing in runs
    )
    ground_truth = {ids[key]: truth[key] for key in keys}

    try:
        mmb.compare(result_1, result_2, ground_truth, result_1_noisy, result_2_noisy,
                    {"noise": args.noise, "interval": args.interval})
    except ValueError as error:
        raise SystemExit(f"compare() failed: {error}")


if __name__ == "__main__":
    main()
