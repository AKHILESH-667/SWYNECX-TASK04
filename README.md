# Task 04: Benchmark and Document (C++)

Simulated logistics allocation project. All data is fictional or synthetic.

## Files
| File | What it is |
|---|---|
| benchmark.cpp | Program: allocation, tests and benchmark |
| data/practice-data.csv | Original input (24 rows, unchanged) |
| data/data-dictionary.csv | Field meanings |
| output/allocation.csv, run-log.txt | Output for the practice data |
| output/validation-results.csv, test-log.txt | Validation evidence |
| output/benchmark-results.csv, benchmark-log.txt | Timing evidence |

## Setup and run (from this folder)
Needs a C++17 compiler (tested with g++ 13.3, Ubuntu).

    g++ -std=c++17 -O2 -Wall -Wextra -pedantic benchmark.cpp -o benchmark
    ./benchmark          # practice data  (Windows: benchmark.exe)
    ./benchmark test     # validation cases
    ./benchmark bench    # timing

## Workflow: original input to output
1. Read data/practice-data.csv and check the header and every row. Bad or missing values stop the run.
2. Sort by priority (high, medium, low), then by shipment_id.
3. First fit: place each shipment in the first vehicle (input order) with enough room.
4. Write output/allocation.csv.

Practice result: 24 of 24 placed, 3 vehicles used, 0 oversized.

## Assumptions
- This is a baseline reconstructed from the supplied input (learning guide step 3); it does not reuse Task 03 code.
- Each row supplies one vehicle with that row's vehicle_capacity, plus one shipment.
- Weight and capacity use the same unnamed practice unit and are positive whole numbers.
- zone is kept as text and does not restrict which vehicle is used.
- Oversized means heavier than the largest vehicle. Such items are listed, never split.

## Validation
8 cases, all passed; see output/validation-results.csv for expected and observed results.
They cover normal, empty, missing, negative, oversized, exact boundary, no room left and duplicate ID.
The practice data has no oversized item, so T05 uses a labeled synthetic one.

## Benchmark method
- Synthetic rows (SYNTH- IDs), seed 42: weight 1-19, capacity 38-96, random zone and priority.
- Sizes 24, 240, 2400, 24000, 96000. Each is run 5 times; the median is reported.
- Timed: copying the data, building the fleet, sorting and first fit. Not timed: data creation and files.
- Machine: Intel Xeon 2.10 GHz (1 core, virtual), g++ -O2.

## Results
| Shipments | Median ms | Vehicle checks |
|---:|---:|---:|
| 24 | 0.003 | 47 |
| 240 | 0.043 | 4096 |
| 2400 | 0.874 | 422812 |
| 24000 | 33.734 | 42780110 |
| 96000 | 469.267 | 686898848 |

Sorting is O(n log n). First fit scans vehicles one by one, so it is O(n x m) for m vehicles.
Here the number of used vehicles grows with n, so the total grows roughly with n squared:
4 times more input (24000 to 96000) gave about 16 times more vehicle checks.
Times at very small sizes are too short to compare reliably.

## Limitations
- Times differ between computers and runs. Vehicle checks should repeat for the same seed and code.
- First fit does not guarantee the fewest vehicles.
- The CSV reader does not support quoted fields or commas inside values.
- Synthetic data contains no oversized items, so oversized handling is tested, not timed.
- A faster search (for example a segment tree of remaining room) is a possible improvement.
