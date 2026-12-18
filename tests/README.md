# Tests

Run all commands from this folder (`tests`).

## test_backend.c

Tests the most important functions in `app/backend.c`: the string list, ingredient search, the hard rules (allergies and allowed categories), ranking of recipes, portion scaling, and saving and reading user profiles.

```
gcc -std=c11 -Wall -Wextra test_backend.c ../app/backend.c ../app/cJSON.c -I../app -o test_backend -lm
./test_backend
```

The program moves into the `app` folder before the tests start, because `search_ingredients` reads `ingredients.txt` from the current folder.

## test_convert_to_amounts_and_units.c

Tests the parsing in `Data/data_processing/convert_to_amounts_and_units.c`: 23 ingredient measurements (for example `1 (400g) tin` and `1.5 kg`) and 2 conversions in cooking instructions.

```
gcc test_convert_to_amounts_and_units.c -o test_convert_to_amounts_and_units -lm
./test_convert_to_amounts_and_units
```

## Results

Each test in `test_backend` prints `[PASS]`. If a test fails, `assert` stops the program and prints the line that failed.

`test_convert_to_amounts_and_units` prints the input and output for each case and ends with the number of tests and failures.
