
/*
 ============================================================
                       MechConvert
          MECHANICAL ENGINEERING CONVERSION TOOLKIT
                       VERSION 4.0
============================================================
 Features:
   - 16 conversion categories
   - SI prefix and scientific notation converter
   - Temperature conversion
   - Unit search by name or symbol
   - Reverse FROM/TO direction
   - Conversion history
   - Favourite conversions (session-based)
   - Export history to CSV
   - Copy last result to clipboard (Windows)
   - 8 terminal colour themes
   - Adjustable display precision
   - Input validation

 Colour Theme Contribution:
   Ahmed Mujtaba - With appreciation and respect.
============================================================
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#endif

#define MAX_HISTORY 100
#define MAX_FAVOURITES 50
#define MAX_TEXT 200
#define MAX_UNIT 40
#define MAX_LINE 160

/* ---------- Theme colours ---------- */

static const char *C_RESET   = "\033[0m";
static const char *C_RED     = "\033[31m";
static const char *C_GREEN   = "\033[32m";
static const char *C_YELLOW  = "\033[33m";
static const char *C_BLUE    = "\033[34m";
static const char *C_MAGENTA = "\033[35m";
static const char *C_CYAN    = "\033[36m";
static const char *C_WHITE   = "\033[37m";
static const char *C_GRAY    = "\033[90m";
static const char *C_BOLD    = "\033[1m";

static int currentTheme = 1;

/* ---------- Ahmed Mujtaba's colour contribution ---------- */

#define C_MECHCONVERT  "\033[34m"       /* Blue */
#define C_SUBTITLE     "\033[32m"       /* Green */
#define C_UNITS        "\033[33m"       /* Yellow */
#define C_PREFIX       "\033[31m"       /* Red */
#define C_HISTORY      "\033[38;5;43m"  /* Teal */
#define C_FAVOURITE    "\033[38;5;208m" /* Orange */
#define C_EXPORT       "\033[36m"       /* Cyan */
#define C_CLIPBOARD    "\033[35m"       /* Purple */
#define C_PRECISION    "\033[37m"       /* White */

/* ---------- Structures ---------- */

typedef struct {
    char description[MAX_TEXT];
} TextEntry;

static TextEntry history[MAX_HISTORY];
static TextEntry favourites[MAX_FAVOURITES];

static int historyCount = 0;
static int favouriteCount = 0;
static int precision = 8;

static char lastResult[MAX_TEXT] = "";

typedef struct {
    const char *symbol;
    const char *name;
    const char *standard;
    double factor;
} Unit;

typedef struct {
    const char *title;
    const Unit *units;
    int count;
} Category;

typedef struct {
    const char *symbol;
    int exponent;
} Prefix;

/* ---------- Unit definitions ---------- */

static const Unit lengthUnits[] = {
    {"mm","Millimetre","SI",0.001},
    {"cm","Centimetre","SI",0.01},
    {"m","Metre","SI",1.0},
    {"km","Kilometre","SI",1000.0},
    {"in","Inch","Imperial / US customary",0.0254},
    {"ft","Foot","Imperial / US customary",0.3048}
};

static const Unit areaUnits[] = {
    {"mm^2","Square millimetre","SI",0.000001},
    {"cm^2","Square centimetre","SI",0.0001},
    {"m^2","Square metre","SI",1.0},
    {"km^2","Square kilometre","SI",1000000.0},
    {"ft^2","Square foot","Imperial / US customary",0.09290304}
};

static const Unit volumeUnits[] = {
    {"cm^3","Cubic centimetre","SI",0.000001},
    {"L","Litre","SI accepted non-SI",0.001},
    {"m^3","Cubic metre","SI",1.0},
    {"mL","Millilitre","SI",0.000001},
    {"US gal","US gallon","US customary",0.003785411784},
    {"Imp gal","Imperial gallon","British Imperial",0.00454609}
};

static const Unit massUnits[] = {
    {"mg","Milligram","SI",0.000001},
    {"g","Gram","SI",0.001},
    {"kg","Kilogram","SI",1.0},
    {"t","Tonne","SI accepted non-SI",1000.0},
    {"lb","Pound","Imperial / US customary",0.45359237}
};

static const Unit pressureUnits[] = {
    {"Pa","Pascal","SI",1.0},
    {"kPa","Kilopascal","SI",1000.0},
    {"MPa","Megapascal","SI",1000000.0},
    {"bar","Bar","Non-SI metric",100000.0},
    {"psi","Pound per square inch","US customary",6894.757293},
    {"atm","Atmosphere","Non-SI",101325.0}
};

static const Unit forceUnits[] = {
    {"N","Newton","SI",1.0},
    {"kN","Kilonewton","SI",1000.0},
    {"MN","Meganewton","SI",1000000.0},
    {"lbf","Pound-force","Imperial / US customary",4.448221615}
};

static const Unit energyUnits[] = {
    {"J","Joule","SI",1.0},
    {"kJ","Kilojoule","SI",1000.0},
    {"MJ","Megajoule","SI",1000000.0},
    {"kcal","Kilocalorie","Non-SI",4184.0},
    {"kWh","Kilowatt-hour","Non-SI accepted for use",3600000.0}
};

static const Unit powerUnits[] = {
    {"W","Watt","SI",1.0},
    {"kW","Kilowatt","SI",1000.0},
    {"MW","Megawatt","SI",1000000.0},
    {"hp","Horsepower","Imperial / US customary",745.699872}
};

static const Unit velocityUnits[] = {
    {"m/s","Metre per second","SI",1.0},
    {"km/h","Kilometre per hour","Metric",1.0/3.6},
    {"mph","Mile per hour","Imperial / US customary",0.44704}
};

static const Unit accelerationUnits[] = {
    {"m/s^2","Metre per second squared","SI",1.0},
    {"ft/s^2","Foot per second squared","Imperial / US customary",0.3048}
};

static const Unit torqueUnits[] = {
    {"N.m","Newton metre","SI",1.0},
    {"kN.m","Kilonewton metre","SI",1000.0},
    {"lb.ft","Pound-foot","Imperial / US customary",1.355817948}
};

static const Unit angularVelocityUnits[] = {
    {"rpm","Revolution per minute","Non-SI",
        2.0*3.14159265358979323846/60.0},
    {"rad/s","Radian per second","SI",1.0},
    {"rev/s","Revolution per second","Non-SI",
        2.0*3.14159265358979323846}
};

static const Unit densityUnits[] = {
    {"kg/m^3","Kilogram per cubic metre","SI",1.0},
    {"g/cm^3","Gram per cubic centimetre","Metric",1000.0}
};

static const Unit flowUnits[] = {
    {"m^3/s","Cubic metre per second","SI",1.0},
    {"m^3/h","Cubic metre per hour","SI derived",1.0/3600.0},
    {"L/min","Litre per minute","Metric",0.001/60.0}
};

/* ---------- Categories ---------- */

static const Category categories[] = {
    {"LENGTH",lengthUnits,6},
    {"AREA",areaUnits,5},
    {"VOLUME",volumeUnits,6},
    {"MASS",massUnits,5},
    {"PRESSURE",pressureUnits,6},
    {"FORCE",forceUnits,4},
    {"ENERGY",energyUnits,5},
    {"POWER",powerUnits,4},
    {"VELOCITY",velocityUnits,3},
    {"ACCELERATION",accelerationUnits,2},
    {"TORQUE",torqueUnits,3},
    {"ANGULAR VELOCITY",angularVelocityUnits,3},
    {"DENSITY",densityUnits,2},
    {"FLOW RATE",flowUnits,3}
};

/* ---------- Theme selection ---------- */

static void setTheme(int theme)
{
    currentTheme = theme;

    switch (theme)
    {
        case 1: /* Classic */
            C_RED     = "\033[31m";
            C_GREEN   = "\033[32m";
            C_YELLOW  = "\033[33m";
            C_BLUE    = "\033[34m";
            C_MAGENTA = "\033[35m";
            C_CYAN    = "\033[36m";
            C_WHITE   = "\033[37m";
            C_GRAY    = "\033[90m";
            C_BOLD    = "\033[1m";
            break;

        case 2: /* Ocean Blue */
            C_RED     = "\033[91m";
            C_GREEN   = "\033[96m";
            C_YELLOW  = "\033[93m";
            C_BLUE    = "\033[94m";
            C_MAGENTA = "\033[95m";
            C_CYAN    = "\033[96m";
            C_WHITE   = "\033[97m";
            C_GRAY    = "\033[90m";
            C_BOLD    = "\033[1m";
            break;

        case 3: /* Sunset */
            C_RED     = "\033[91m";
            C_GREEN   = "\033[93m";
            C_YELLOW  = "\033[33m";
            C_BLUE    = "\033[94m";
            C_MAGENTA = "\033[95m";
            C_CYAN    = "\033[96m";
            C_WHITE   = "\033[97m";
            C_GRAY    = "\033[90m";
            C_BOLD    = "\033[1m";
            break;

        case 4: /* Forest */
            C_RED     = "\033[91m";
            C_GREEN   = "\033[92m";
            C_YELLOW  = "\033[93m";
            C_BLUE    = "\033[36m";
            C_MAGENTA = "\033[35m";
            C_CYAN    = "\033[96m";
            C_WHITE   = "\033[97m";
            C_GRAY    = "\033[90m";
            C_BOLD    = "\033[1m";
            break;

        case 5: /* Purple */
            C_RED     = "\033[91m";
            C_GREEN   = "\033[92m";
            C_YELLOW  = "\033[93m";
            C_BLUE    = "\033[94m";
            C_MAGENTA = "\033[95m";
            C_CYAN    = "\033[35m";
            C_WHITE   = "\033[97m";
            C_GRAY    = "\033[90m";
            C_BOLD    = "\033[1m";
            break;

        case 6: /* Monochrome */
            C_RED     = "\033[37m";
            C_GREEN   = "\033[37m";
            C_YELLOW  = "\033[37m";
            C_BLUE    = "\033[37m";
            C_MAGENTA = "\033[37m";
            C_CYAN    = "\033[37m";
            C_WHITE   = "\033[97m";
            C_GRAY    = "\033[90m";
            C_BOLD    = "\033[1m";
            break;

        case 7: /* Matrix */
            C_RED     = "\033[91m";
            C_GREEN   = "\033[92m";
            C_YELLOW  = "\033[32m";
            C_BLUE    = "\033[36m";
            C_MAGENTA = "\033[32m";
            C_CYAN    = "\033[92m";
            C_WHITE   = "\033[97m";
            C_GRAY    = "\033[90m";
            C_BOLD    = "\033[1m";
            break;

        case 8: /* High Contrast */
            C_RED     = "\033[91m";
            C_GREEN   = "\033[92m";
            C_YELLOW  = "\033[93m";
            C_BLUE    = "\033[94m";
            C_MAGENTA = "\033[95m";
            C_CYAN    = "\033[96m";
            C_WHITE   = "\033[97m";
            C_GRAY    = "\033[37m";
            C_BOLD    = "\033[1m";
            break;
    }
}

/* ---------- Windows terminal colours ---------- */

static void enableColors(void)
{
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    if (out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode))
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
}

/* ---------- Basic interface ---------- */

static void clearScreen(void)
{
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

static void pauseScreen(void)
{
    char line[8];

    printf("\n%sPress ENTER to continue...%s", C_YELLOW, C_RESET);
    (void)fgets(line, sizeof(line), stdin);
}

static void printHeader(const char *title)
{
    printf("\n%s%s", C_MAGENTA, C_BOLD);

    printf("============================================================\n");
    printf("                 %s\n", title);
    printf("============================================================\n");

    printf("%s", C_RESET);
}

/* ---------- Input validation ---------- */

static int getChoice(int min, int max)
{
    char line[MAX_LINE], extra;
    int choice;

    for (;;)
    {
        printf("%sEnter your choice: %s", C_YELLOW, C_RESET);

        if (!fgets(line, sizeof(line), stdin))
        {
            clearerr(stdin);
            continue;
        }

        if (sscanf(line, " %d %c", &choice, &extra) == 1 &&
            choice >= min && choice <= max)
            return choice;

        printf("%sInvalid choice. Enter a number from %d to %d.%s\n",
               C_RED, min, max, C_RESET);
    }
}

static double getValue(void)
{
    char line[MAX_LINE], extra;
    double value;

    for (;;)
    {
        printf("%sEnter value: %s", C_YELLOW, C_RESET);

        if (!fgets(line, sizeof(line), stdin))
        {
            clearerr(stdin);
            continue;
        }

        if (sscanf(line, " %lf %c", &value, &extra) == 1 &&
            isfinite(value))
            return value;

        printf("%sInvalid number. Try again.%s\n", C_RED, C_RESET);
    }
}

static void getWord(const char *prompt, char *buffer, size_t size)
{
    for (;;)
    {
        printf("%s%s%s", C_YELLOW, prompt, C_RESET);

        if (!fgets(buffer, (int)size, stdin))
        {
            clearerr(stdin);
            continue;
        }

        buffer[strcspn(buffer, "\r\n")] = '\0';

        if (buffer[0] != '\0')
            return;

        printf("%sInput cannot be empty.%s\n", C_RED, C_RESET);
    }
}

/* ---------- Case-insensitive search ---------- */

static int containsIgnoreCase(const char *text, const char *query)
{
    size_t n = strlen(query);

    if (n == 0)
        return 1;

    for (; *text; text++)
    {
        size_t i = 0;

        while (i < n && text[i] &&
               tolower((unsigned char)text[i]) ==
               tolower((unsigned char)query[i]))
            i++;

        if (i == n)
            return 1;
    }

    return 0;
}

/* ---------- Unit selection ---------- */

static int chooseUnit(const Unit units[], int count, const char *direction)
{
    char query[MAX_UNIT];
    int matches[32], matchCount = 0;

    printf("\nSearch %s unit by name or symbol.\n", direction);

    getWord("Search (or type * to show all units): ",
            query, sizeof(query));

    for (int i = 0; i < count; i++)
    {
        if (strcmp(query, "*") == 0 ||
            containsIgnoreCase(units[i].symbol, query) ||
            containsIgnoreCase(units[i].name, query))
        {
            matches[matchCount++] = i;
        }
    }

    if (matchCount == 0)
    {
        printf("%sNo matching unit found. Please search again.%s\n",
               C_RED, C_RESET);

        return chooseUnit(units, count, direction);
    }

    printf("\n%sMatching units:%s\n", C_CYAN, C_RESET);

    for (int j = 0; j < matchCount; j++)
    {
        int i = matches[j];

        printf(" %s%d.%s %-9s - %-32s [%s]\n",
               C_GREEN, j + 1, C_RESET,
               units[i].symbol, units[i].name, units[i].standard);
    }

    printf("Select a result:\n");

    return matches[getChoice(1, matchCount) - 1];
}

/* ---------- History ---------- */

static void addHistory(const char *entry)
{
    if (historyCount < MAX_HISTORY)
    {
        snprintf(history[historyCount].description,
                 MAX_TEXT, "%s", entry);

        historyCount++;
    }
    else
    {
        memmove(&history[0], &history[1],
                sizeof(TextEntry) * (MAX_HISTORY - 1));

        snprintf(history[MAX_HISTORY - 1].description,
                 MAX_TEXT, "%s", entry);
    }
}

static void showHistory(void)
{
    printHeader("CONVERSION HISTORY");

    if (!historyCount)
        printf("%sNo conversions yet.%s\n", C_YELLOW, C_RESET);

    for (int i = 0; i < historyCount; i++)
    {
        printf("%s%3d.%s %s\n",
               C_GREEN, i + 1, C_RESET,
               history[i].description);
    }

    pauseScreen();
}

/* ---------- Favourites ---------- */

static void addFavourite(const char *entry)
{
    if (favouriteCount >= MAX_FAVOURITES)
    {
        printf("%sFavourite list is full (maximum %d).%s\n",
               C_RED, MAX_FAVOURITES, C_RESET);
        return;
    }

    snprintf(favourites[favouriteCount].description,
             MAX_TEXT, "%s", entry);

    favouriteCount++;

    printf("%sAdded to favourites.%s\n", C_GREEN, C_RESET);
}

static void showFavourites(void)
{
    printHeader("FAVOURITE CONVERSIONS");

    if (!favouriteCount)
        printf("%sNo favourites saved yet.%s\n", C_YELLOW, C_RESET);

    for (int i = 0; i < favouriteCount; i++)
    {
        printf("%s%2d.%s %s\n",
               C_CYAN, i + 1, C_RESET,
               favourites[i].description);
    }

    printf("\nFavourites are kept only while this program is running.\n");

    pauseScreen();
}

/* ---------- Export history to CSV ---------- */

static void exportHistory(void)
{
    char filename[100];
    FILE *file;

    printHeader("EXPORT CONVERSION HISTORY");

    if (!historyCount)
    {
        printf("%sThere is no history to export.%s\n", C_YELLOW, C_RESET);
        pauseScreen();
        return;
    }

    printf("Enter file name (example: conversions.csv): ");

    if (!fgets(filename, sizeof(filename), stdin))
    {
        clearerr(stdin);
        pauseScreen();
        return;
    }

    filename[strcspn(filename, "\r\n")] = '\0';

    if (!filename[0])
        strcpy(filename, "conversion_history.csv");

    file = fopen(filename, "w");

    if (!file)
    {
        printf("%sCould not create the file. Check the folder permissions.%s\n",
               C_RED, C_RESET);

        pauseScreen();
        return;
    }

    fprintf(file, "No,Conversion\n");

    for (int i = 0; i < historyCount; i++)
    {
        fprintf(file, "%d,\"", i + 1);

        for (const char *p = history[i].description; *p; p++)
        {
            if (*p == '"')
                fputc('"', file);

            fputc(*p, file);
        }

        fprintf(file, "\"\n");
    }

    fclose(file);

    printf("%sExported %d records to %s%s\n",
           C_GREEN, historyCount, filename, C_RESET);

    pauseScreen();
}

/* ---------- Windows clipboard ---------- */

static void copyLastResult(void)
{
    printHeader("COPY LAST RESULT");

    if (!lastResult[0])
    {
        printf("%sThere is no result to copy yet.%s\n",
               C_YELLOW, C_RESET);

        pauseScreen();
        return;
    }

#ifdef _WIN32

    {
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE,
                                     strlen(lastResult) + 1);

        if (!memory)
        {
            printf("%sCould not allocate clipboard memory.%s\n",
                   C_RED, C_RESET);
        }
        else
        {
            char *data = (char *)GlobalLock(memory);

            if (data)
            {
                strcpy(data, lastResult);
                GlobalUnlock(memory);

                if (OpenClipboard(NULL))
                {
                    EmptyClipboard();

                    if (SetClipboardData(CF_TEXT, memory))
                    {
                        printf("%sCopied to clipboard:%s %s\n",
                               C_GREEN, C_RESET, lastResult);

                        memory = NULL;
                    }
                    else
                    {
                        printf("%sClipboard operation failed.%s\n",
                               C_RED, C_RESET);
                    }

                    CloseClipboard();
                }
                else
                {
                    printf("%sCould not open the Windows clipboard.%s\n",
                           C_RED, C_RESET);
                }
            }

            if (memory)
                GlobalFree(memory);
        }
    }

#else

    printf("Clipboard copying is implemented for Windows in this version.\n");
    printf("Last result: %s\n", lastResult);

#endif

    pauseScreen();
}

/* ---------- General unit converter ---------- */

static void convertUnits(const Category *category)
{
    int from, to, reverse, save;

    double value, result, factor;

    char record[MAX_TEXT];

    printHeader(category->title);

    printf("There are %d units in this category.\n",
           category->count);

    from = chooseUnit(category->units, category->count, "FROM");

    to = chooseUnit(category->units, category->count, "TO");

    printf("\n1. Continue with selected direction\n");
    printf("2. Reverse FROM and TO\n");
    printf("0. Cancel\n");

    reverse = getChoice(0, 2);

    if (reverse == 0)
        return;

    if (reverse == 2)
    {
        int temp = from;
        from = to;
        to = temp;
    }

    value = getValue();

    factor = category->units[from].factor /
             category->units[to].factor;

    result = value * factor;

    printHeader("CONVERSION RESULT");

    printf("%sInput value       :%s %.*g %s (%s)\n",
           C_CYAN, C_RESET,
           precision, value,
           category->units[from].symbol,
           category->units[from].name);

    printf("%sConverted value   :%s %.*g %s (%s)\n",
           C_GREEN, C_RESET,
           precision, result,
           category->units[to].symbol,
           category->units[to].name);

    printf("%sUnit system       :%s %s -> %s\n",
           C_YELLOW, C_RESET,
           category->units[from].standard,
           category->units[to].standard);

    printf("%sConversion factor :%s %.12g\n",
           C_MAGENTA, C_RESET, factor);

    printf("%sCalculation       :%s %.*g x %.12g = %.*g\n",
           C_BLUE, C_RESET,
           precision, value, factor,
           precision, result);

    snprintf(record, sizeof(record),
             "%.*g %s (%s) = %.*g %s (%s)",
             precision, value,
             category->units[from].symbol,
             category->units[from].name,
             precision, result,
             category->units[to].symbol,
             category->units[to].name);

    snprintf(lastResult, sizeof(lastResult), "%s", record);

    addHistory(record);

    printf("\nSave this conversion as a favourite? (1=Yes, 0=No): ");

    save = getChoice(0, 1);

    if (save)
        addFavourite(record);

    printf("%sConversion added to history.%s\n",
           C_GREEN, C_RESET);

    pauseScreen();
}

/* ---------- Temperature converter ---------- */

static void temperatureConverter(void)
{
    const Unit units[] = {
        {"C","Celsius","SI derived unit",1.0},
        {"F","Fahrenheit","Imperial / US customary",1.0},
        {"K","Kelvin","SI base unit",1.0}
    };

    int from, to, reverse, save;

    double value, celsius, result;

    char record[MAX_TEXT];

    printHeader("TEMPERATURE CONVERTER");

    from = chooseUnit(units, 3, "FROM");

    to = chooseUnit(units, 3, "TO");

    printf("\n1. Continue with selected direction\n");
    printf("2. Reverse FROM and TO\n");
    printf("0. Cancel\n");

    reverse = getChoice(0, 2);

    if (!reverse)
        return;

    if (reverse == 2)
    {
        int temp = from;
        from = to;
        to = temp;
    }

    value = getValue();

    if ((from == 0 && value < -273.15) ||
        (from == 1 && value < -459.67) ||
        (from == 2 && value < 0.0))
    {
        printf("%sInvalid temperature: below absolute zero.%s\n",
               C_RED, C_RESET);

        pauseScreen();
        return;
    }

    /* Convert input temperature to Celsius. */

    if (from == 0)
        celsius = value;
    else if (from == 1)
        celsius = (value - 32.0) * 5.0 / 9.0;
    else
        celsius = value - 273.15;

    /* Convert Celsius to target unit. */

    if (to == 0)
        result = celsius;
    else if (to == 1)
        result = celsius * 9.0 / 5.0 + 32.0;
    else
        result = celsius + 273.15;

    printHeader("TEMPERATURE RESULT");

    printf("%sInput value     :%s %.*g %s\n",
           C_CYAN, C_RESET, precision, value,
           units[from].symbol);

    printf("%sConverted value :%s %.*g %s\n",
           C_GREEN, C_RESET, precision, result,
           units[to].symbol);

    printf("%sMethod          :%s Convert through Celsius, then to target unit.\n",
           C_YELLOW, C_RESET);

    snprintf(record, sizeof(record),
             "%.*g %s (%s) = %.*g %s (%s)",
             precision, value,
             units[from].symbol, units[from].name,
             precision, result,
             units[to].symbol, units[to].name);

    snprintf(lastResult, sizeof(lastResult), "%s", record);

    addHistory(record);

    printf("\nSave this conversion as a favourite? (1=Yes, 0=No): ");

    save = getChoice(0, 1);

    if (save)
        addFavourite(record);

    printf("%sConversion added to history.%s\n",
           C_GREEN, C_RESET);

    pauseScreen();
}

/* ---------- SI prefixes ---------- */

static const Prefix prefixes[] = {
    {"q",-30},
    {"r",-27},
    {"y",-24},
    {"z",-21},
    {"a",-18},
    {"f",-15},
    {"p",-12},
    {"n",-9},
    {"u",-6},
    {"m",-3},
    {"none",0},
    {"k",3},
    {"M",6},
    {"G",9},
    {"T",12},
    {"P",15},
    {"E",18},
    {"Z",21},
    {"Y",24},
    {"R",27},
    {"Q",30}
};

/* ---------- SI prefix converter ---------- */

static void prefixConverter(void)
{
    int choice, exponent = 0, found = 0;

    double value, result;

    char unit[MAX_UNIT];
    char prefix[8];
    char record[MAX_TEXT];

    printHeader("SI PREFIX CONVERTER");

    printf("%s1. Scientific/decimal value to SI prefix%s\n",
           C_GREEN, C_RESET);

    printf("%s2. SI prefix to decimal and scientific notation%s\n",
           C_CYAN, C_RESET);

    choice = getChoice(1, 2);

    if (choice == 1)
    {
        printf("\nExamples: 1e-6, 2.5e3, 0.000001\n");

        value = getValue();

        getWord("Enter base unit (m, g, s, W, etc.): ",
                unit, sizeof(unit));

        if (value != 0.0)
        {
            exponent = (int)(floor(log10(fabs(value)) / 3.0) * 3.0);

            if (exponent > 30)
                exponent = 30;

            if (exponent < -30)
                exponent = -30;
        }

        result = value / pow(10.0, exponent);

        const char *sym = "";

        for (size_t i = 0;
             i < sizeof(prefixes) / sizeof(prefixes[0]); i++)
        {
            if (prefixes[i].exponent == exponent)
            {
                sym = prefixes[i].symbol;
                found = 1;
                break;
            }
        }

        if (!found)
            sym = "";

        if (strcmp(sym, "none") == 0)
            sym = "";

        printHeader("SI PREFIX RESULT");

        printf("%sOriginal value :%s %.*g %s\n",
               C_CYAN, C_RESET, precision, value, unit);

        printf("%sSI prefix      :%s %.*g %s%s\n",
               C_GREEN, C_RESET, precision, result, sym, unit);

        printf("%sPower of ten   :%s 10^%d\n",
               C_YELLOW, C_RESET, exponent);

        snprintf(record, sizeof(record),
                 "%.*g %s = %.*g %s%s",
                 precision, value, unit,
                 precision, result, sym, unit);
    }
    else
    {
        value = getValue();

        getWord("Enter SI prefix (use 'none' for no prefix): ",
                prefix, sizeof(prefix));

        getWord("Enter base unit (m, g, s, W, etc.): ",
                unit, sizeof(unit));

        for (size_t i = 0;
             i < sizeof(prefixes) / sizeof(prefixes[0]); i++)
        {
            if (strcmp(prefix, prefixes[i].symbol) == 0)
            {
                exponent = prefixes[i].exponent;
                found = 1;
                break;
            }
        }

        if (!found)
        {
            printf("%sInvalid SI prefix. Please try again.%s\n",
                   C_RED, C_RESET);

            pauseScreen();
            return;
        }

        result = value * pow(10.0, exponent);

        printHeader("SI PREFIX RESULT");

        printf("%sPrefix value       :%s %.*g %s%s\n",
               C_CYAN, C_RESET,
               precision, value, prefix, unit);

        printf("%sDecimal value      :%s %.*g %s\n",
               C_GREEN, C_RESET,
               precision, result, unit);

        printf("%sScientific notation:%s %.10e %s\n",
               C_YELLOW, C_RESET, result, unit);

        printf("%sPower of ten       :%s 10^%d\n",
               C_MAGENTA, C_RESET, exponent);

        snprintf(record, sizeof(record),
                 "%.*g %s%s = %.*g %s",
                 precision, value, prefix, unit,
                 precision, result, unit);
    }

    snprintf(lastResult, sizeof(lastResult), "%s", record);

    addHistory(record);

    printf("%sConversion added to history.%s\n",
           C_GREEN, C_RESET);

    pauseScreen();
}

/* ---------- Display precision ---------- */

static void setPrecision(void)
{
    printHeader("DISPLAY PRECISION");

    printf("Current significant digits: %d\n", precision);

    printf("Choose significant digits (1 to 12).\n");

    precision = getChoice(1, 12);

    printf("%sPrecision updated to %d significant digits.%s\n",
           C_GREEN, precision, C_RESET);

    pauseScreen();
}

/* ---------- Theme menu ---------- */

static void chooseTheme(void)
{
    printHeader("TERMINAL THEME");

    printf("%s1. Classic       - Cyan and Green%s\n",
           C_GREEN, C_RESET);

    printf("%s2. Ocean Blue    - Blue and Cyan%s\n",
           C_BLUE, C_RESET);

    printf("%s3. Sunset        - Red, Yellow and Magenta%s\n",
           C_YELLOW, C_RESET);

    printf("%s4. Forest        - Green and Cyan%s\n",
           C_GREEN, C_RESET);

    printf("%s5. Purple        - Purple and Magenta%s\n",
           C_MAGENTA, C_RESET);

    printf("%s6. Monochrome    - White and Grey%s\n",
           C_WHITE, C_RESET);

    printf("%s7. Matrix        - Green terminal style%s\n",
           C_GREEN, C_RESET);

    printf("%s8. High Contrast - Bright colours%s\n",
           C_CYAN, C_RESET);

    printf("\n");

    setTheme(getChoice(1, 8));

    printf("%sTheme updated successfully!%s\n",
           C_GREEN, C_RESET);

    pauseScreen();
}

/* ---------- Help ---------- */

static void showHelp(void)
{
    printHeader("HELP / INSTRUCTIONS");

    printf("1. Select a conversion category.\n");

    printf("2. Search for a FROM and TO unit using its name or symbol.\n");

    printf("   Type * to display all units in that category.\n");

    printf("3. Enter the value to convert and review the result.\n");

    printf("4. You can reverse the FROM and TO direction.\n");

    printf("5. Save useful conversions as favourites.\n");

    printf("6. Export history to a CSV file for Excel.\n");

    printf("7. Use Copy Last Result to copy the most recent result.\n");

    printf("8. SI prefix examples: 1e-6 means 1 x 10^-6.\n");

    printf("9. History and favourites reset when the program closes.\n");

    printf("10. Select Change Theme to choose from eight colour themes.\n");

    printf("\nColour Theme Contribution: Ahmed Mujtaba\n");

    pauseScreen();
}

/* ---------- Main menu ---------- */

static void showMainMenu(void)
{
    /* MechConvert title - Blue */
    printf("\n%s%s", C_MECHCONVERT, C_BOLD);

    printf("============================================================\n");
    printf("                       MechConvert\n");
    printf("============================================================\n");

    printf("%s", C_RESET);

    /* Toolkit subtitle - Green */
    printf("\n%sMECHANICAL ENGINEERING CONVERSION TOOLKIT%s\n\n",
           C_SUBTITLE, C_RESET);

    /* All 15 physical conversion categories - Yellow */
    printf("%s 1. Length                 2. Area%s\n",
           C_UNITS, C_RESET);

    printf("%s 3. Volume                 4. Mass%s\n",
           C_UNITS, C_RESET);

    printf("%s 5. Temperature            6. Pressure%s\n",
           C_UNITS, C_RESET);

    printf("%s 7. Force                  8. Energy%s\n",
           C_UNITS, C_RESET);

    printf("%s 9. Power                 10. Velocity%s\n",
           C_UNITS, C_RESET);

    printf("%s11. Acceleration          12. Torque%s\n",
           C_UNITS, C_RESET);

    printf("%s13. Angular Velocity      14. Density%s\n",
           C_UNITS, C_RESET);

    printf("%s15. Flow Rate%s\n",
           C_UNITS, C_RESET);

    /* SI Prefix Converter - Red */
    printf("\n%s16. SI Prefix Converter%s\n",
           C_PREFIX, C_RESET);

    /* Conversion History - Teal */
    printf("\n%s17. Conversion History%s\n",
           C_HISTORY, C_RESET);

    /* Favourite Conversions - Orange */
    printf("%s18. Favourite Conversions%s\n",
           C_FAVOURITE, C_RESET);

    /* Export History - Cyan */
    printf("%s19. Export History to CSV%s\n",
           C_EXPORT, C_RESET);

    /* Copy Last Result - Purple */
    printf("%s20. Copy Last Result%s\n",
           C_CLIPBOARD, C_RESET);

    /* Display Precision - White */
    printf("%s21. Display Precision%s\n",
           C_PRECISION, C_RESET);

    /* Other menu options */
    printf("\n%s22. Change Theme%s\n",
           C_CYAN, C_RESET);

    printf("%s23. Help / Instructions%s\n",
           C_GREEN, C_RESET);

    printf("\n%s 0. Exit%s\n",
           C_RED, C_RESET);

    /* Tribute to Ahmed Mujtaba */
    printf("\n%sColour Theme Contribution: Ahmed Mujtaba%s\n",
           C_FAVOURITE, C_RESET);
}

/* ---------- Main function ---------- */

int main(void)
{
    int choice;

    enableColors();

    setTheme(1);

    do
    {
        clearScreen();

        showMainMenu();

        choice = getChoice(0, 23);

        if (choice >= 1 && choice <= 4)
        {
            convertUnits(&categories[choice - 1]);
        }
        else if (choice >= 6 && choice <= 15)
        {
            convertUnits(&categories[choice - 2]);
        }
        else
        {
            switch (choice)
            {
                case 5:
                    temperatureConverter();
                    break;

                case 16:
                    prefixConverter();
                    break;

                case 17:
                    showHistory();
                    break;

                case 18:
                    showFavourites();
                    break;

                case 19:
                    exportHistory();
                    break;

                case 20:
                    copyLastResult();
                    break;

                case 21:
                    setPrecision();
                    break;

                case 22:
                    chooseTheme();
                    break;

                case 23:
                    showHelp();
                    break;

                case 0:
                    printf("\n%sThank you for using MechConvert!\n%s",
                           C_GREEN, C_RESET);
                    break;
            }
        }

    } while (choice != 0);

    return 0;
}
