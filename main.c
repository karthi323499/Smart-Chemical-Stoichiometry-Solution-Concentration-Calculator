#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_FORMULA 80
#define NA 6.02214076e23
#define MAX_DEPTH 20

typedef struct {
    char symbol[4];
    char name[24];
    double atomicMass;
} Element;

typedef union {
    double mass;
    double moles;
} AmountValue;

static const Element defaults[] = {
    {"H","Hydrogen",1.008},{"He","Helium",4.0026},
    {"Li","Lithium",6.94},{"Be","Beryllium",9.0122},
    {"B","Boron",10.81},{"C","Carbon",12.011},
    {"N","Nitrogen",14.007},{"O","Oxygen",15.999},
    {"F","Fluorine",18.998},{"Ne","Neon",20.180},
    {"Na","Sodium",22.990},{"Mg","Magnesium",24.305},
    {"Al","Aluminium",26.982},{"Si","Silicon",28.085},
    {"P","Phosphorus",30.974},{"S","Sulfur",32.06},
    {"Cl","Chlorine",35.45},{"Ar","Argon",39.948},
    {"K","Potassium",39.098},{"Ca","Calcium",40.078},
    {"Cr","Chromium",51.996},{"Mn","Manganese",54.938},
    {"Fe","Iron",55.845},{"Co","Cobalt",58.933},
    {"Ni","Nickel",58.693},{"Cu","Copper",63.546},
    {"Zn","Zinc",65.38},{"Br","Bromine",79.904},
    {"Ag","Silver",107.868},{"I","Iodine",126.904},
    {"Ba","Barium",137.327},{"Hg","Mercury",200.592}
};

static Element *elements = NULL;
static int elementCount = 0, capacity = 0;
static int pos = 0;
static char formula[MAX_FORMULA];

int findElement(const char *symbol) {
    for (int i = 0; i < elementCount; i++) {
        if (strcmp(elements[i].symbol, symbol) == 0) return i;
    }
    return -1;
}

int addElement(const char *symbol, const char *name, double mass) {
    if (findElement(symbol) >= 0 || mass <= 0) return 0;

    if (elementCount == capacity) {
        int newCap = capacity * 2;
        Element *tmp = (Element *)realloc(elements, newCap * sizeof(Element));
        if (!tmp) return 0;
        elements = tmp;
        capacity = newCap;
    }

    strncpy(elements[elementCount].symbol, symbol, 3);
    elements[elementCount].symbol[3] = '\0';
    strncpy(elements[elementCount].name, name, 23);
    elements[elementCount].name[23] = '\0';
    elements[elementCount].atomicMass = mass;
    elementCount++;
    return 1;
}

void loadElements(void) {
    FILE *fp;
    capacity = 40;
    elements = (Element *)malloc(capacity * sizeof(Element));
    if (!elements) {
        printf("Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < (int)(sizeof(defaults) / sizeof(defaults[0])); i++) {
        addElement(defaults[i].symbol, defaults[i].name, defaults[i].atomicMass);
    }

    fp = fopen("elements.txt", "r");
    if (fp) {
        char line[100], sym[4], name[24];
        double mass;
        while (fgets(line, sizeof(line), fp)) {
            if (sscanf(line, " %3[^,],%23[^,],%lf", sym, name, &mass) == 3) {
                addElement(sym, name, mass);
            }
        }
        fclose(fp);
    }
}

/* Recursive parser: reads a group until ')' or end of formula. */
double parseGroup(int depth, int *ok) {
    double total = 0.0;
    if (depth > MAX_DEPTH) {
        *ok = 0;
        return 0.0;
    }

    while (formula[pos] && formula[pos] != ')') {
        char symbol[4] = "";
        int idx, count;
        double part;

        if (formula[pos] == '(') {
            pos++;
            part = parseGroup(depth + 1, ok);
            if (!*ok || formula[pos] != ')') {
                *ok = 0;
                return 0.0;
            }
            pos++;
            count = 1;
            if (isdigit((unsigned char)formula[pos])) {
                count = 0;
                while (isdigit((unsigned char)formula[pos])) {
                    count = count * 10 + formula[pos] - '0';
                    pos++;
                }
            }
            if (count <= 0) {
                *ok = 0;
                return 0.0;
            }
            total += part * count;
        } else if (isupper((unsigned char)formula[pos])) {
            symbol[0] = formula[pos++];
            if (islower((unsigned char)formula[pos])) {
                symbol[1] = formula[pos++];
                symbol[2] = '\0';
            }
            idx = findElement(symbol);
            if (idx < 0) {
                *ok = 0;
                return 0.0;
            }

            count = 1;
            if (isdigit((unsigned char)formula[pos])) {
                count = 0;
                while (isdigit((unsigned char)formula[pos])) {
                    count = count * 10 + formula[pos] - '0';
                    pos++;
                }
            }
            if (count <= 0) {
                *ok = 0;
                return 0.0;
            }
            total += elements[idx].atomicMass * count;
        } else {
            *ok = 0;
            return 0.0;
        }
    }
    return total;
}

double molarMass(const char *f, int *ok) {
    double result;
    strncpy(formula, f, MAX_FORMULA - 1);
    formula[MAX_FORMULA - 1] = '\0';
    pos = 0;
    *ok = 1;
    result = parseGroup(0, ok);
    if (formula[pos] == ')') *ok = 0;
    if (formula[pos] != '\0') *ok = 0;
    if (result <= 0) *ok = 0;
    return result;
}

void saveHistory(const char *description) {
    FILE *fp = fopen("history.txt", "a");
    if (fp) {
        fprintf(fp, "%s\n", description);
        fclose(fp);
    } else {
        printf("Warning: could not write history.txt\n");
    }
}

void molarMassMenu(void) {
    char f[MAX_FORMULA], record[180];
    int ok;
    double mm;

    printf("Enter formula (e.g. H2SO4 or Ca(OH)2): ");
    if (scanf("%79s", f) != 1) return;

    mm = molarMass(f, &ok);
    if (ok) {
        printf("Molar mass of %s = %.3f g/mol\n", f, mm);
        snprintf(record, sizeof(record), "Molar mass | %s | %.3f g/mol", f, mm);
        saveHistory(record);
    } else {
        printf("Invalid formula or unknown element.\n");
    }
}

void conversionMenu(void) {
    char f[MAX_FORMULA];
    int ok, choice;
    double mm, value, moles;

    printf("Formula: ");
    if (scanf("%79s", f) != 1) return;
    mm = molarMass(f, &ok);
    if (!ok) {
        printf("Invalid formula.\n");
        return;
    }

    printf("1 Mass(g)->moles 2 Moles->mass(g) 3 Moles->particles\nChoice: ");
    if (scanf("%d", &choice) != 1) return;

    if (choice == 1) {
        printf("Mass in g: ");
        if (scanf("%lf", &value) != 1 || value <= 0) {
            puts("Value must be positive.");
            return;
        }
        moles = value / mm;
    } else if (choice == 2 || choice == 3) {
        printf("Moles: ");
        if (scanf("%lf", &value) != 1 || value <= 0) {
            puts("Value must be positive.");
            return;
        }
        moles = value;
    } else {
        puts("Invalid choice.");
        return;
    }

    if (choice == 1) printf("Amount = %.6f mol\n", moles);
    if (choice == 2) printf("Mass = %.6f g\n", moles * mm);
    if (choice == 3) printf("Particles = %.6e\n", moles * NA);
    saveHistory("Mole / mass / particle conversion completed");
}

void limitingMenu(void) {
    char f1[MAX_FORMULA], f2[MAX_FORMULA], fp[MAX_FORMULA];
    int ok1, ok2, okp, a, b, c;
    double n1, n2, extent, productMM, theoretical, actual;

    printf("Reactant 1 formula and available moles: ");
    if (scanf("%79s%lf", f1, &n1) != 2) return;
    printf("Reactant 2 formula and available moles: ");
    if (scanf("%79s%lf", f2, &n2) != 2) return;
    printf("Balanced coefficients a b c for aA + bB -> cP: ");
    if (scanf("%d%d%d", &a, &b, &c) != 3) return;
    printf("Product formula: ");
    if (scanf("%79s", fp) != 1) return;

    if (n1 <= 0 || n2 <= 0 || a <= 0 || b <= 0 || c <= 0) {
        puts("All amounts and coefficients must be positive.");
        return;
    }

    productMM = molarMass(fp, &okp);
    (void)molarMass(f1, &ok1);
    (void)molarMass(f2, &ok2);
    if (!ok1 || !ok2 || !okp) {
        puts("Invalid chemical formula.");
        return;
    }

    extent = (n1 / a < n2 / b) ? n1 / a : n2 / b;
    theoretical = extent * c * productMM;
    printf("Limiting reactant: %s\n", (n1 / a < n2 / b) ? f1 : f2);
    printf("Theoretical product mass = %.4f g\n", theoretical);
    printf("Actual product mass (g, 0 if not measured): ");
    if (scanf("%lf", &actual) != 1) return;
    if (actual > 0) {
        printf("Percentage yield = %.2f%%\n", 100.0 * actual / theoretical);
    }
    saveHistory("Limiting reagent / yield calculation completed");
}

void concentrationMenu(void) {
    int choice;
    double n, volume, solvent, mass, totalMass, nFactor, n2;

    printf("1 Molarity 2 Molality 3 Normality 4 Mole fraction\n");
    printf("5 %% w/w 6 %% w/v 7 ppm (dilute water)\nChoice: ");
    if (scanf("%d", &choice) != 1) return;

    switch (choice) {
    case 1:
        printf("Moles and solution volume (L): ");
        if (scanf("%lf%lf", &n, &volume) != 2) return;
        if (n <= 0 || volume <= 0) { puts("Values must be positive."); break; }
        printf("Molarity = %.6f mol/L\n", n / volume);
        break;
    case 2:
        printf("Moles and solvent mass (kg): ");
        if (scanf("%lf%lf", &n, &solvent) != 2) return;
        if (n <= 0 || solvent <= 0) { puts("Values must be positive."); break; }
        printf("Molality = %.6f mol/kg\n", n / solvent);
        break;
    case 3:
        printf("Molarity and n-factor: ");
        if (scanf("%lf%lf", &n, &nFactor) != 2) return;
        if (n <= 0 || nFactor <= 0) { puts("Values must be positive."); break; }
        printf("Normality = %.6f eq/L\n", n * nFactor);
        break;
    case 4:
        printf("Moles of component and other components: ");
        if (scanf("%lf%lf", &n, &n2) != 2) return;
        if (n < 0 || n2 < 0 || n + n2 <= 0) { puts("Invalid amounts."); break; }
        printf("Mole fraction = %.6f\n", n / (n + n2));
        break;
    case 5:
        printf("Solute mass and total solution mass (g): ");
        if (scanf("%lf%lf", &mass, &totalMass) != 2) return;
        if (mass < 0 || totalMass <= 0 || mass > totalMass) { puts("Invalid masses."); break; }
        printf("%% w/w = %.4f%%\n", 100 * mass / totalMass);
        break;
    case 6:
        printf("Solute mass (g) and solution volume (mL): ");
        if (scanf("%lf%lf", &mass, &volume) != 2) return;
        if (mass < 0 || volume <= 0) { puts("Invalid values."); break; }
        printf("%% w/v = %.4f%%\n", 100 * mass / volume);
        break;
    case 7:
        printf("Concentration in mg/L: ");
        if (scanf("%lf", &mass) != 1) return;
        if (mass < 0) { puts("Value cannot be negative."); break; }
        printf("Approximate ppm = %.4f ppm\n", mass);
        break;
    default:
        puts("Invalid choice.");
        return;
    }
    saveHistory("Solution concentration calculation completed");
}

void dilutionMenu(void) {
    int choice;
    double m1, m2, v2, v1, mm, mass;
    char f[MAX_FORMULA];

    printf("1 Find stock volume V1 2 Mass for target molarity\nChoice: ");
    if (scanf("%d", &choice) != 1) return;

    if (choice == 1) {
        printf("M1, M2 and final volume V2 (same volume unit): ");
        if (scanf("%lf%lf%lf", &m1, &m2, &v2) != 3) return;
        if (m1 <= 0 || m2 <= 0 || v2 <= 0 || m2 > m1) {
            puts("Check values: M1 must be >= M2 and all positive.");
            return;
        }
        v1 = m2 * v2 / m1;
        printf("Required stock volume V1 = %.4f (same volume unit)\n", v1);
    } else if (choice == 2) {
        int ok;
        printf("Formula, target molarity (mol/L), final volume (L): ");
        if (scanf("%79s%lf%lf", f, &m2, &v2) != 3) return;
        mm = molarMass(f, &ok);
        if (!ok || m2 <= 0 || v2 <= 0) {
            puts("Invalid input.");
            return;
        }
        mass = m2 * v2 * mm;
        printf("Required solute mass = %.4f g\n", mass);
    } else {
        puts("Invalid choice.");
        return;
    }
    saveHistory("Dilution / solute mass calculation completed");
}

void elementMenu(void) {
    int choice, i;
    char sym[4], name[24];
    double mass;

    printf("1 Search 2 Add 3 View all\nChoice: ");
    if (scanf("%d", &choice) != 1) return;

    if (choice == 1) {
        printf("Symbol: ");
        if (scanf("%3s", sym) != 1) return;
        i = findElement(sym);
        if (i >= 0) {
            printf("%s - %s : %.4f g/mol\n",
                   elements[i].symbol, elements[i].name, elements[i].atomicMass);
        } else {
            puts("Element not found.");
        }
    } else if (choice == 2) {
        printf("Symbol Name AtomicMass: ");
        if (scanf("%3s%23s%lf", sym, name, &mass) != 3) return;
        if (addElement(sym, name, mass)) puts("Element added in this session.");
        else puts("Could not add: duplicate, invalid mass or memory error.");
    } else if (choice == 3) {
        for (i = 0; i < elementCount; i++) {
            printf("%-3s %-15s %.4f\n",
                   elements[i].symbol, elements[i].name, elements[i].atomicMass);
        }
    } else {
        puts("Invalid choice.");
    }
}

void historyMenu(void) {
    int choice;
    FILE *fp;
    char line[220];

    printf("1 View history 2 Clear history\nChoice: ");
    if (scanf("%d", &choice) != 1) return;

    if (choice == 1) {
        fp = fopen("history.txt", "r");
        if (!fp) {
            puts("No history file yet.");
            return;
        }
        while (fgets(line, sizeof(line), fp)) fputs(line, stdout);
        fclose(fp);
    } else if (choice == 2) {
        fp = fopen("history.txt", "w");
        if (fp) {
            fclose(fp);
            puts("History cleared.");
        } else {
            puts("Could not clear history.");
        }
    } else {
        puts("Invalid choice.");
    }
}

int main(void) {
    int choice;
    loadElements();

    do {
        printf("\n=== CHEMICAL STOICHIOMETRY & SOLUTION CALCULATOR ===\n");
        printf("1 Molar mass\n2 Mole-mass-particle conversion\n");
        printf("3 Limiting reagent and yield\n4 Solution concentration\n");
        printf("5 Dilution / mass of solute\n6 Element database\n");
        printf("7 Calculation history\n8 Exit\nChoice: ");

        if (scanf("%d", &choice) != 1) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            choice = 0;
        }

        switch (choice) {
        case 1: molarMassMenu(); break;
        case 2: conversionMenu(); break;
        case 3: limitingMenu(); break;
        case 4: concentrationMenu(); break;
        case 5: dilutionMenu(); break;
        case 6: elementMenu(); break;
        case 7: historyMenu(); break;
        case 8: puts("Thank you. Program closed."); break;
        default: puts("Invalid menu choice. Enter 1 to 8.");
        }
    } while (choice != 8);

    free(elements);
    return 0;
}
