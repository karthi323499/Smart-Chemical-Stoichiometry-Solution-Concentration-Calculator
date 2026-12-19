# Chemical Stoichiometry & Solution Concentration Calculator

A menu-driven C program for introductory Chemical Engineering calculations.

## Team

| Name | Register number |
|---|---|
| Karthikeyan G | 26CH022 |
| Nagul L | 26CH026 |
| Murugan S | 26CH025 |
| Nithishkumar R | 26CH029 |

**Institution:** KPR Institute of Engineering and Technology  
**Department:** Chemical Engineering  
**Academic year:** 2026–2027  
**Project guide:** Ms G.S. Nanghini

## Features

1. Molar-mass calculation from a chemical formula (including round-bracket groups).
2. Conversion between mass, moles and particles.
3. Two-reactant limiting-reagent and theoretical-yield estimation.
4. Solution concentration: molarity, molality, normality, mole fraction, % w/w, % w/v and dilute-solution ppm.
5. Dilution using M1V1 = M2V2 and solute-mass calculation.
6. Element lookup, add and list operations.
7. Calculation history stored in `history.txt`.

## Requirements

- GCC or another C11-compatible C compiler.
- Windows, Linux or macOS.

## Compile and run

### Linux / macOS
```bash
gcc -std=c11 -Wall -Wextra -pedantic main.c -o chemcalc
./chemcalc
```

### Windows (MinGW GCC)
```bash
gcc -std=c11 -Wall -Wextra -pedantic main.c -o chemcalc.exe
chemcalc.exe
```

The program includes a built-in teaching dataset of common elements. If you want to add more elements permanently, create an `elements.txt` file in this format, one record per line:

```text
Symbol,ElementName,AtomicMass
```

The program appends calculation descriptions to `history.txt` in the working directory.

## Repository files

- `main.c` — C source code.
- `Chemical_Stoichiometry_Project_Report.pdf` — full academic project report.
- `elements.txt` — optional extension file for element records.
- `.gitignore` — ignores generated executable and calculation history.

## Limitations

This is an educational calculator, not validated laboratory or process-design software. The formula parser supports element symbols, integer subscripts and nested round parentheses. It does not support hydrates, ionic charges, isotope notation or square-bracket complexes. The reaction-yield module handles two reactants and one product using coefficients supplied by the user from an already balanced equation. Check formulas, units, atomic masses and chemical assumptions independently before practical use.

## Testing note

Compile and run the program on your own computer and verify each menu option with sample inputs before relying on its results.
