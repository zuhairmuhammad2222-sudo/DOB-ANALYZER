// ============================================================================
//  COMPLETE DATE OF BIRTH (DOB) ANALYZER
//  Takes the date of birth in three steps (day -> month -> year) and shows
//  everything that can be derived from it.
//
//  Compile : g++ -std=c++11 -O2 -o dob_analyzer dob_analyzer.cpp
//  Run     : ./dob_analyzer          (Windows: dob_analyzer.exe)
//
//  All date maths is done with our own day-number functions (no mktime), so it
//  works for any year from 1900 onwards and is not affected by DST/time zones.
// ============================================================================

#include <iostream>
#include <iomanip>
#include <string>
#include <ctime>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <sstream>
using namespace std;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef long long ll;

// Works on old compilers (C++98) where std::to_string does not exist
template <typename T>
string toStr(T value) {
    ostringstream oss;
    oss << value;
    return oss.str();
}

// ============================================================================
// 1. CORE DATE MATHEMATICS
// ============================================================================

bool isLeapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int daysInMonth(int m, int y) {
    static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m == 2 && isLeapYear(y)) return 29;
    return days[m - 1];
}

// Days since 1970-01-01 for a civil date (works for any Gregorian date)
ll daysFromCivil(int y, int m, int d) {
    y -= (m <= 2);
    ll era = (y >= 0 ? y : y - 399) / 400;
    ll yoe = y - era * 400;
    ll doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    ll doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

// Inverse of the function above
void civilFromDays(ll z, int &y, int &m, int &d) {
    z += 719468;
    ll era = (z >= 0 ? z : z - 146096) / 146097;
    ll doe = z - era * 146097;
    ll yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    ll yy = yoe + era * 400;
    ll doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    ll mp = (5 * doy + 2) / 153;
    d = (int)(doy - (153 * mp + 2) / 5 + 1);
    m = (int)(mp < 10 ? mp + 3 : mp - 9);
    y = (int)(yy + (m <= 2));
}

// 0 = Sunday ... 6 = Saturday   (1970-01-01 was a Thursday)
int weekdayIndex(ll days) {
    ll w = (days + 4) % 7;
    if (w < 0) w += 7;
    return (int)w;
}

string dayName(int idx) {
    static const string n[] = { "Sunday", "Monday", "Tuesday", "Wednesday",
                                "Thursday", "Friday", "Saturday" };
    return n[idx];
}

string monthName(int m) {
    static const string n[] = { "January", "February", "March", "April", "May", "June",
                                "July", "August", "September", "October", "November", "December" };
    return n[m - 1];
}

string fmtDate(ll days) {
    int y, m, d;
    civilFromDays(days, y, m, d);
    return toStr(d) + " " + monthName(m) + " " + toStr(y) +
           " (" + dayName(weekdayIndex(days)) + ")";
}

string withCommas(ll n) {
    string s = toStr(n < 0 ? -n : n);
    for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ",");
    return (n < 0 ? "-" : "") + s;
}

string ordinal(int n) {
    int r100 = n % 100, r10 = n % 10;
    if (r100 >= 11 && r100 <= 13) return toStr(n) + "th";
    if (r10 == 1) return toStr(n) + "st";
    if (r10 == 2) return toStr(n) + "nd";
    if (r10 == 3) return toStr(n) + "rd";
    return toStr(n) + "th";
}

int dayOfYear(int y, int m, int d) {
    int total = d;
    for (int i = 1; i < m; i++) total += daysInMonth(i, y);
    return total;
}

// ISO-8601 week number
int weekHelperP(int yy) {
    return (yy + yy / 4 - yy / 100 + yy / 400) % 7;
}

int weeksInYear(int y) {
    return (weekHelperP(y) == 4 || weekHelperP(y - 1) == 3) ? 53 : 52;
}

int isoWeek(int y, int m, int d) {
    int wd = weekdayIndex(daysFromCivil(y, m, d));
    if (wd == 0) wd = 7;                         // Monday=1 ... Sunday=7
    int w = (dayOfYear(y, m, d) - wd + 10) / 7;
    if (w < 1) return weeksInYear(y - 1);
    if (w > weeksInYear(y)) return 1;
    return w;
}

// Birthday date inside a given year (Feb 29 babies celebrate on Feb 28 in common years)
ll birthdayInYear(int year, int dobM, int dobD) {
    int d = dobD;
    if (dobM == 2 && dobD == 29 && !isLeapYear(year)) d = 28;
    return daysFromCivil(year, dobM, d);
}

// ============================================================================
// 2. ISLAMIC (HIJRI) CALENDAR  - tabular/civil algorithm (can differ by 1-2 days
//    from the moon-sighting calendar)
// ============================================================================

void toHijri(ll daysSinceEpoch, int &hy, int &hm, int &hd) {
    ll jdn = daysSinceEpoch + 2440588;          // Julian Day Number
    ll l = jdn - 1948440 + 10632;
    ll n = (l - 1) / 10631;
    l = l - 10631 * n + 354;
    ll j = ((10985 - l) / 5316) * ((50 * l) / 17719) + (l / 5670) * ((43 * l) / 15238);
    l = l - ((30 - j) / 15) * ((17719 * j) / 50) - (j / 16) * ((15238 * j) / 43) + 29;
    hm = (int)((24 * l) / 709);
    hd = (int)(l - (709 * hm) / 24);
    hy = (int)(30 * n + j - 30);
}

string hijriMonthName(int m) {
    static const string n[] = { "Muharram", "Safar", "Rabi' al-Awwal", "Rabi' al-Thani",
                                "Jumada al-Awwal", "Jumada al-Thani", "Rajab", "Sha'ban",
                                "Ramadan", "Shawwal", "Dhu al-Qi'dah", "Dhu al-Hijjah" };
    return n[m - 1];
}

// ============================================================================
// 3. ZODIAC, CULTURE, NUMEROLOGY, MOON
// ============================================================================

// Index 0..11 = sign that STARTS in month 1..12
struct ZodiacInfo { const char *name, *symbol, *element, *ruler; };
static const ZodiacInfo ZODIAC[12] = {
    { "Aquarius",    "The Water Bearer", "Air",   "Saturn / Uranus"  },   // starts Jan 20
    { "Pisces",      "The Fish",         "Water", "Jupiter / Neptune"},   // Feb 19
    { "Aries",       "The Ram",          "Fire",  "Mars"             },   // Mar 21
    { "Taurus",      "The Bull",         "Earth", "Venus"            },   // Apr 20
    { "Gemini",      "The Twins",        "Air",   "Mercury"          },   // May 21
    { "Cancer",      "The Crab",         "Water", "The Moon"         },   // Jun 21
    { "Leo",         "The Lion",         "Fire",  "The Sun"          },   // Jul 23
    { "Virgo",       "The Maiden",       "Earth", "Mercury"          },   // Aug 23
    { "Libra",       "The Scales",       "Air",   "Venus"            },   // Sep 23
    { "Scorpio",     "The Scorpion",     "Water", "Mars / Pluto"     },   // Oct 23
    { "Sagittarius", "The Archer",       "Fire",  "Jupiter"          },   // Nov 22
    { "Capricorn",   "The Sea-Goat",     "Earth", "Saturn"           }    // Dec 22
};

const ZodiacInfo &getWesternZodiac(int d, int m) {
    static const int cutoff[12] = { 20, 19, 21, 20, 21, 21, 23, 23, 23, 23, 22, 22 };
    int idx = (d >= cutoff[m - 1]) ? (m - 1) : ((m + 10) % 12);   // previous month's sign
    return ZODIAC[idx];
}

string getChineseAnimal(int y) {
    static const string a[] = { "Rat", "Ox", "Tiger", "Rabbit", "Dragon", "Snake",
                                "Horse", "Goat", "Monkey", "Rooster", "Dog", "Pig" };
    return a[((y - 4) % 12 + 12) % 12];
}

string getChineseElement(int y) {
    static const string e[] = { "Metal", "Metal", "Water", "Water", "Wood",
                                "Wood", "Fire", "Fire", "Earth", "Earth" };
    return e[y % 10];
}

string getBirthstone(int m) {
    static const string s[] = { "Garnet", "Amethyst", "Aquamarine / Bloodstone", "Diamond",
                                "Emerald", "Pearl / Moonstone", "Ruby", "Peridot",
                                "Sapphire", "Opal / Tourmaline", "Topaz / Citrine",
                                "Turquoise / Tanzanite" };
    return s[m - 1];
}

string getBirthFlower(int m) {
    static const string f[] = { "Carnation / Snowdrop", "Violet / Primrose", "Daffodil",
                                "Daisy / Sweet Pea", "Lily of the Valley", "Rose / Honeysuckle",
                                "Larkspur / Water Lily", "Gladiolus / Poppy",
                                "Aster / Morning Glory", "Marigold", "Chrysanthemum",
                                "Narcissus / Holly" };
    return f[m - 1];
}

// Northern-hemisphere seasons (astronomical, approximate dates)
string getSeason(int d, int m) {
    if ((m == 3 && d >= 20) || m == 4 || m == 5 || (m == 6 && d < 21)) return "Spring";
    if ((m == 6 && d >= 21) || m == 7 || m == 8 || (m == 9 && d < 22)) return "Summer";
    if ((m == 9 && d >= 22) || m == 10 || m == 11 || (m == 12 && d < 21)) return "Autumn";
    return "Winter";
}

string getGeneration(int y) {
    if (y >= 2013) return "Generation Alpha (2013 - present)";
    if (y >= 1997) return "Generation Z (1997 - 2012)";
    if (y >= 1981) return "Millennial / Gen Y (1981 - 1996)";
    if (y >= 1965) return "Generation X (1965 - 1980)";
    if (y >= 1946) return "Baby Boomer (1946 - 1964)";
    if (y >= 1928) return "Silent Generation (1928 - 1945)";
    return "Greatest Generation (born before 1928)";
}

string getLifeStage(int age) {
    if (age < 1)  return "Infant";
    if (age < 3)  return "Toddler";
    if (age < 13) return "Child";
    if (age < 20) return "Teenager";
    if (age < 40) return "Young adult";
    if (age < 65) return "Middle-aged adult";
    return "Senior citizen";
}

// Numerology -------------------------------------------------------------
int reduceNum(int n) {
    while (n > 9 && n != 11 && n != 22 && n != 33) {
        int s = 0;
        while (n > 0) { s += n % 10; n /= 10; }
        n = s;
    }
    return n;
}

int lifePathNumber(int d, int m, int y) {
    return reduceNum(reduceNum(d) + reduceNum(m) + reduceNum(y));
}

string lifePathMeaning(int n) {
    switch (n) {
        case 1:  return "Leader - independent, ambitious, original";
        case 2:  return "Peacemaker - cooperative, sensitive, diplomatic";
        case 3:  return "Communicator - creative, expressive, social";
        case 4:  return "Builder - practical, disciplined, reliable";
        case 5:  return "Adventurer - curious, adaptable, freedom-loving";
        case 6:  return "Nurturer - caring, responsible, family-minded";
        case 7:  return "Seeker - analytical, thoughtful, spiritual";
        case 8:  return "Achiever - driven, strategic, business-minded";
        case 9:  return "Humanitarian - compassionate, idealistic, generous";
        case 11: return "Master number 11 - intuitive, inspiring, visionary";
        case 22: return "Master number 22 - the master builder, big-picture doer";
        case 33: return "Master number 33 - the master teacher, selfless guide";
    }
    return "";
}

// Moon phase on the birth date (approximate) -------------------------------
void moonOnDate(ll daysSinceEpoch, string &phase, double &illum, double &age) {
    const double SYNODIC = 29.530588853;
    double jd = (double)(daysSinceEpoch + 2440588);           // noon of that day
    age = fmod(jd - 2451550.1, SYNODIC);                      // new moon: 6 Jan 2000
    if (age < 0) age += SYNODIC;
    illum = (1.0 - cos(2.0 * M_PI * age / SYNODIC)) / 2.0 * 100.0;
    if      (age < 1.85)  phase = "New Moon";
    else if (age < 5.54)  phase = "Waxing Crescent";
    else if (age < 9.23)  phase = "First Quarter";
    else if (age < 12.92) phase = "Waxing Gibbous";
    else if (age < 16.61) phase = "Full Moon";
    else if (age < 20.30) phase = "Waning Gibbous";
    else if (age < 23.99) phase = "Last Quarter";
    else if (age < 27.68) phase = "Waning Crescent";
    else                  phase = "New Moon";
}

// ============================================================================
// 4. INPUT / OUTPUT HELPERS
// ============================================================================

int readInt(const string &prompt, int lo, int hi) {
    int v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= lo && v <= hi) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return v;
        }
        if (cin.eof()) { cout << "\nInput ended. Exiting.\n"; exit(1); }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "   Invalid input. Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

void header(const string &title) {
    cout << "\n=================================================================\n";
    cout << " " << title << "\n";
    cout << "=================================================================\n";
}

void row(const string &label, const string &value) {
    cout << left << setw(32) << label << ": " << value << "\n";
}

// "passed X ago" / "in X days" text for a milestone
string statusText(ll targetDay, ll today) {
    ll diff = targetDay - today;
    if (diff == 0) return "  <-- TODAY!";
    if (diff > 0)  return "  (in " + withCommas(diff) + " days)";
    return "  (passed " + withCommas(-diff) + " days ago)";
}

// ============================================================================
// MAIN
// ============================================================================

int main() {
    // ---- current date & time -------------------------------------------------
    time_t now = time(0);
    tm *lt = localtime(&now);
    int curY = 1900 + lt->tm_year, curM = 1 + lt->tm_mon, curD = lt->tm_mday;
    int curH = lt->tm_hour, curMin = lt->tm_min, curS = lt->tm_sec;
    ll today = daysFromCivil(curY, curM, curD);

    cout << "=================================================================\n";
    cout << "        COMPLETE DATE OF BIRTH (DOB) ANALYZER SYSTEM\n";
    cout << "=================================================================\n";
    cout << "Today is " << fmtDate(today) << "\n\n";
    cout << "Please enter your date of birth in three steps.\n\n";

    // ---- three-step input with validation -------------------------------------
    int dobD, dobM, dobY;
    while (true) {
        dobD = readInt("Step 1/3 - Enter DAY of birth   (1-31)  : ", 1, 31);
        dobM = readInt("Step 2/3 - Enter MONTH of birth (1-12)  : ", 1, 12);
        dobY = readInt("Step 3/3 - Enter YEAR of birth  (1900-" + toStr(curY) + "): ", 1900, curY);

        if (dobD > daysInMonth(dobM, dobY)) {
            cout << "\n[ERROR] " << monthName(dobM) << " " << dobY << " has only "
                 << daysInMonth(dobM, dobY) << " days. Please enter the date again.\n\n";
            continue;
        }
        if (daysFromCivil(dobY, dobM, dobD) > today) {
            cout << "\n[ERROR] That date is in the future. Please enter the date again.\n\n";
            continue;
        }
        break;
    }

    ll birthDay = daysFromCivil(dobY, dobM, dobD);

    // ---- exact age (years, months, days) ---------------------------------------
    int ageY = curY - dobY, ageM = curM - dobM, ageD = curD - dobD;
    if (ageD < 0) {
        ageM--;
        int pm = curM - 1, py = curY;
        if (pm == 0) { pm = 12; py--; }
        ageD += daysInMonth(pm, py);
    }
    if (ageM < 0) { ageM += 12; ageY--; }

    // ---- totals lived ------------------------------------------------------------
    ll totalDays    = today - birthDay;
    ll secToday     = curH * 3600LL + curMin * 60LL + curS;
    ll totalSeconds = totalDays * 86400LL + secToday;
    ll totalMinutes = totalSeconds / 60;
    ll totalHours   = totalSeconds / 3600;
    ll totalWeeks   = totalDays / 7;
    ll totalMonths  = ageY * 12LL + ageM;

    // ---- leap days lived through (29 Feb occurrences between birth and today) ---
    int leapDaysLived = 0;
    for (int y = dobY; y <= curY; y++) {
        if (!isLeapYear(y)) continue;
        ll feb29 = daysFromCivil(y, 2, 29);
        if (feb29 >= birthDay && feb29 <= today) leapDaysLived++;
    }

    // ---- next birthday --------------------------------------------------------
    int nextYear = curY;
    if (birthdayInYear(curY, dobM, dobD) < today) nextYear++;
    ll nextBday = birthdayInYear(nextYear, dobM, dobD);
    ll daysToBday = nextBday - today;
    int turningAge = nextYear - dobY;

    int bornDoy = dayOfYear(dobY, dobM, dobD);
    int yearLen = isLeapYear(dobY) ? 366 : 365;
    int bornWd = weekdayIndex(birthDay);

    // ========================================================================
    // 1. BIRTH DATE & CALENDAR DETAILS
    // ========================================================================
    header("1. BIRTH DATE & CALENDAR DETAILS");
    row("Date of birth", toStr(dobD) + " " + monthName(dobM) + " " + toStr(dobY));
    row("Day of the week born", dayName(bornWd) + (bornWd == 0 || bornWd == 6 ? " (weekend)" : " (weekday)"));
    row("Day of the year", toStr(bornDoy) + " of " + toStr(yearLen) +
                           "  (" + toStr(yearLen - bornDoy) + " days left in that year)");
    row("ISO week number", "Week " + toStr(isoWeek(dobY, dobM, dobD)) + " of " + toStr(dobY));
    row("Born in a leap year?", isLeapYear(dobY) ? "Yes" : "No");
    row("Days in your birth month", toStr(daysInMonth(dobM, dobY)));
    row("Quarter of the year", "Q" + toStr((dobM - 1) / 3 + 1));
    row("Decade", toStr(dobY / 10 * 10) + "s");
    row("Century", ordinal((dobY - 1) / 100 + 1) + " century");
    row("Season born (N. hemisphere)", getSeason(dobD, dobM));
    {
        int hy, hm, hd;
        toHijri(birthDay, hy, hm, hd);
        row("Islamic (Hijri) birth date", toStr(hd) + " " + hijriMonthName(hm) + " " + toStr(hy) + " AH (approx.)");
    }
    {
        string phase; double illum, mage;
        moonOnDate(birthDay, phase, illum, mage);
        cout << left << setw(32) << "Moon phase on your birth day" << ": " << phase
             << " (about " << fixed << setprecision(0) << illum << "% lit, moon age "
             << setprecision(1) << mage << " days)\n";
    }

    // ========================================================================
    // 2. EXACT AGE
    // ========================================================================
    header("2. YOUR EXACT AGE");
    row("Exact age", toStr(ageY) + " years, " + toStr(ageM) + " months, " + toStr(ageD) + " days");
    row("Life stage", getLifeStage(ageY));
    {
        int hy1, hm1, hd1, hy2, hm2, hd2;
        toHijri(birthDay, hy1, hm1, hd1);
        toHijri(today, hy2, hm2, hd2);
        int hijriAge = hy2 - hy1;
        if (hm2 < hm1 || (hm2 == hm1 && hd2 < hd1)) hijriAge--;
        row("Age in Hijri years (approx.)", toStr(hijriAge) + " years");
    }
    row("Today in this year", "Day " + toStr(dayOfYear(curY, curM, curD)) + " of " +
                              toStr(isLeapYear(curY) ? 366 : 365));

    // ========================================================================
    // 3. TIME LIVED
    // ========================================================================
    header("3. TOTAL TIME YOU HAVE LIVED");
    row("Total months", withCommas(totalMonths));
    row("Total weeks", withCommas(totalWeeks) + " (+" + toStr(totalDays % 7) + " days)");
    row("Total days", withCommas(totalDays));
    row("Total hours", withCommas(totalHours));
    row("Total minutes", withCommas(totalMinutes));
    row("Total seconds", withCommas(totalSeconds));
    row("29 Feb leap days you have seen", toStr(leapDaysLived));
    {
        double km = 29.78 * (double)totalSeconds;      // Earth's orbital speed ~29.78 km/s
        row("Distance travelled around Sun", withCommas((ll)km) + " km (approx.)");
    }

    // ========================================================================
    // 4. NEXT BIRTHDAY
    // ========================================================================
    header("4. YOUR NEXT BIRTHDAY");
    if (daysToBday == 0) {
        cout << "***  HAPPY BIRTHDAY!  Today you turn " << turningAge << "!  ***\n";
    } else {
        row("Next birthday", fmtDate(nextBday));
        row("You will turn", toStr(turningAge) + " years old");
        row("Countdown", withCommas(daysToBday) + " days (" + toStr(daysToBday / 7) +
                         " weeks + " + toStr(daysToBday % 7) + " days)");
        if (dobM == 2 && dobD == 29 && !isLeapYear(nextYear))
            cout << "(Born on 29 Feb: celebrated on 28 Feb in non-leap years.)\n";
    }
    cout << "\nBirthday weekdays for the next few years:\n";
    for (int i = 0; i < 5; i++) {
        int yr = curY + i;
        ll b = birthdayInYear(yr, dobM, dobD);
        if (b < today) continue;
        cout << "  " << setw(4) << yr << " (age " << setw(3) << (yr - dobY) << ") : "
             << dayName(weekdayIndex(b)) << "\n";
    }

    // ========================================================================
    // 5. ZODIAC & CULTURE
    // ========================================================================
    header("5. ZODIAC, BIRTHSTONE & CULTURE");
    {
        const ZodiacInfo &z = getWesternZodiac(dobD, dobM);
        row("Western zodiac", string(z.name) + " - " + z.symbol);
        row("Zodiac element", z.element);
        row("Ruling planet(s)", z.ruler);
    }
    row("Chinese zodiac", getChineseElement(dobY) + " " + getChineseAnimal(dobY) +
                          (dobY % 2 == 0 ? " (Yang)" : " (Yin)"));
    if (dobM <= 2)
        cout << "   Note: Chinese years start at Lunar New Year (late Jan - mid Feb),\n"
                "   so if you were born before it, your animal is that of "
             << (dobY - 1) << ": " << getChineseElement(dobY - 1) << " " << getChineseAnimal(dobY - 1) << ".\n";
    row("Birthstone", getBirthstone(dobM));
    row("Birth flower", getBirthFlower(dobM));
    row("Generation", getGeneration(dobY));

    // ========================================================================
    // 6. NUMEROLOGY
    // ========================================================================
    header("6. NUMEROLOGY (for fun)");
    int lp = lifePathNumber(dobD, dobM, dobY);
    row("Life path number", toStr(lp));
    row("Meaning", lifePathMeaning(lp));
    row("Birthday number", toStr(reduceNum(dobD)));

    // ========================================================================
    // 7. YOUR AGE ON OTHER PLANETS
    // ========================================================================
    header("7. YOUR AGE ON OTHER PLANETS");
    {
        double earthYears = totalDays / 365.25;
        struct P { const char *name; double period; };
        const P planets[] = { {"Mercury", 0.2408467}, {"Venus", 0.61519726}, {"Earth", 1.0},
                              {"Mars", 1.8808158}, {"Jupiter", 11.862615}, {"Saturn", 29.447498} };
        for (int i = 0; i < 6; i++) {
            cout << left << setw(32) << planets[i].name << ": " << fixed << setprecision(2)
                 << earthYears / planets[i].period << " years\n";
        }
    }

    // ========================================================================
    // 8. LIFE STATISTICS (rough averages)
    // ========================================================================
    header("8. FUN LIFE STATISTICS (rough averages)");
    row("Heartbeats so far (~72/min)", "~" + withCommas(totalMinutes * 72));
    row("Breaths taken so far (~16/min)", "~" + withCommas(totalMinutes * 16));
    row("Blinks so far (~15/min awake)", "~" + withCommas(totalMinutes * 2 / 3 * 15));
    row("Hours slept (~8 h/day)", "~" + withCommas(totalHours / 3));
    row("Years spent sleeping", "~" + toStr(ageY / 3) + " years");

    // ========================================================================
    // 9. MILESTONES
    // ========================================================================
    header("9. DAY MILESTONES");
    {
        const ll ms[] = { 1000, 5000, 10000, 15000, 20000, 25000, 30000 };
        for (int i = 0; i < 7; i++) {
            string label = withCommas(ms[i]) + "th day";
            cout << left << setw(32) << label << ": " << fmtDate(birthDay + ms[i])
                 << statusText(birthDay + ms[i], today) << "\n";
        }
        ll bil = 1000000000LL / 86400;
        cout << left << setw(32) << "1 billion seconds old" << ": " << fmtDate(birthDay + bil)
             << statusText(birthDay + bil, today) << "\n";
        ll two = 2000000000LL / 86400;
        cout << left << setw(32) << "2 billion seconds old" << ": " << fmtDate(birthDay + two)
             << statusText(birthDay + two, today) << "\n";
    }

    header("10. BIG BIRTHDAYS");
    {
        const int ages[] = { 18, 21, 25, 40, 50, 60, 70, 100 };
        for (int i = 0; i < 8; i++) {
            ll b = birthdayInYear(dobY + ages[i], dobM, dobD);
            string label = ordinal(ages[i]) + " birthday";
            cout << left << setw(32) << label << ": " << fmtDate(b) << statusText(b, today) << "\n";
        }
    }

    cout << "\n=================================================================\n";
    cout << " Zodiac, numerology and the moon phase are for entertainment;\n";
    cout << " the Hijri date is the tabular calendar and may differ by 1-2 days.\n";
    cout << "=================================================================\n";

    cout << "\nPress Enter to exit...";
    cin.get();
    return 0;
}
