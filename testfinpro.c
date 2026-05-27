#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

// COLORS
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"

#define CLEAR_SCREEN "\033[2J\033[H"

// LIMITS
#define HR_MIN     60
#define HR_MAX     100

#define SPO2_MIN   95

#define TEMP_MIN   36.1
#define TEMP_MAX   37.5

// GRAPH
#define GRAPH_W    70
#define GRAPH_H    18

// PATIENT
typedef struct {

    int heart_rate;
    int spo2;

    float temperature;

    int systolic;
    int diastolic;

    int respiration;

    int hr_history[GRAPH_W];
    int spo2_history[GRAPH_W];

    int history_index;
    int tick;

} Patient;

// INIT
void init_patient(Patient *p) {

    p->heart_rate = 82;
    p->spo2 = 98;

    p->temperature = 36.8;

    p->systolic = 120;
    p->diastolic = 80;

    p->respiration = 16;

    p->history_index = 0;
    p->tick = 0;

    for (int i = 0; i < GRAPH_W; i++) {

        p->hr_history[i] =
            82 +
            (int)(10 * sin(i * 0.25));

        p->spo2_history[i] =
            98 +
            (int)(0.5 * sin(i * 0.15));
    }
}

// SOUND
void normal_beep() {

#ifdef _WIN32
    Beep(1000, 80);
#else
    printf("\a");
    fflush(stdout);
#endif
}

void warning_beep() {

#ifdef _WIN32

    Beep(850, 120);
    Sleep(50);
    Beep(850, 120);

#else

    for (int i = 0; i < 2; i++) {

        printf("\a");
        fflush(stdout);

        usleep(100000);
    }

#endif
}

void critical_beep() {

#ifdef _WIN32

    for (int i = 0; i < 4; i++) {

        Beep(1500, 70);
        Sleep(30);
    }

#else

    for (int i = 0; i < 4; i++) {

        printf("\a");
        fflush(stdout);

        usleep(60000);
    }

#endif
}

// UPDATE
void update_patient(Patient *p) {

    // HEART RATE
    p->heart_rate =
        82 +
        (int)(10 * sin(p->tick * 0.22)) +
        (rand() % 5 - 2);

    p->spo2 =
        98 +
        (int)(0.5 * sin(p->tick * 0.15)) +
        (rand() % 2);

    p->temperature =
        36.7 +
        ((rand() % 5) / 10.0);

    p->systolic =
        118 +
        (int)(4 * sin(p->tick * 0.12));

    p->diastolic =
        78 +
        (int)(3 * sin(p->tick * 0.12));

    p->respiration =
        16 +
        (rand() % 3);

    // WARNING / CRITICAL
    int phase = p->tick % 120;

    if (phase >= 75 && phase < 90) {

        int rise = phase - 75;

        p->heart_rate += rise * 2;
        p->spo2 -= rise / 2;
        p->temperature += rise * 0.05;
    }

    if (phase >= 90 && phase < 100) {

        p->heart_rate += 35;
        p->spo2 -= 7;
        p->temperature += 1.2;
    }

    // LIMIT BIAR STABIL
    if (p->heart_rate < 45)
        p->heart_rate = 45;

    if (p->heart_rate > 150)
        p->heart_rate = 150;

    if (p->spo2 < 82)
        p->spo2 = 82;

    if (p->spo2 > 100)
        p->spo2 = 100;

    // SAVE HISTORY
    p->hr_history[p->history_index] =
        p->heart_rate;

    p->spo2_history[p->history_index] =
        p->spo2;

    p->history_index =
        (p->history_index + 1) % GRAPH_W;

    p->tick++;
}

// STATUS
const char* status_color(int critical,
                        int warning) {

    if (critical)
        return RED BOLD;

    if (warning)
        return YELLOW BOLD;

    return GREEN BOLD;
}

const char* status_text(int critical,
                        int warning) {

    if (critical)
        return "CRITICAL";

    if (warning)
        return "WARNING";

    return "NORMAL";
}

// ICU GRAPH
void draw_graph(const char *title,
                const char *color,
                int history[],
                int idx,
                int minv,
                int maxv) {

    printf("%s%s%s\n",
        color,
        title,
        RESET);

    int vals[GRAPH_W];

    for (int i = 0; i < GRAPH_W; i++) {

        vals[i] =
            history[(idx + i) % GRAPH_W];
    }

    for (int row = GRAPH_H - 1;
        row >= 0;
        row--) {

        printf("%s|%s",
            CYAN,
            RESET);

        for (int col = 0;
            col < GRAPH_W;
            col++) {

            int v = vals[col];

            int y =
                (v - minv) *
                (GRAPH_H - 1) /
                (maxv - minv);

            if (y < 0)
                y = 0;

            if (y >= GRAPH_H)
                y = GRAPH_H - 1;

            if (y == row) {

                printf("%s█%s",
                    color,
                    RESET);

            } else if (row == GRAPH_H / 2) {

                printf("%s·%s",
                    CYAN,
                    RESET);

            } else {

                printf(" ");
            }
        }

        printf("%s|%s\n",
            CYAN,
            RESET);
    }

    printf("%s+",
        CYAN);

    for (int i = 0; i < GRAPH_W; i++)
        printf("-");

    printf("+%s\n",
        RESET);

    printf(" %d",
        minv);

    for (int i = 0;
        i < GRAPH_W - 8;
        i++)
        printf(" ");

    printf("%d\n",
        maxv);
}

// DISPLAY
void display(Patient *p) {

    int hr_crit =
        p->heart_rate > 120 ||
        p->heart_rate < 50;

    int hr_warn =
        !hr_crit &&
        (p->heart_rate > HR_MAX ||
        p->heart_rate < HR_MIN);

    int spo2_crit =
        p->spo2 < 90;

    int spo2_warn =
        !spo2_crit &&
        p->spo2 < SPO2_MIN;

    int temp_crit =
        p->temperature > 39;

    int temp_warn =
        !temp_crit &&
        p->temperature > TEMP_MAX;

    int any_crit =
        hr_crit ||
        spo2_crit ||
        temp_crit;

    int any_warn =
        hr_warn ||
        spo2_warn ||
        temp_warn;

    // SOUND
    if (any_crit)
        critical_beep();

    else if (any_warn)
        warning_beep();

    else
        normal_beep();

    printf(CLEAR_SCREEN);

    // HEADER
    printf("%s+=======================================================================+%s\n",
        CYAN,
        RESET);

    printf("%s|%s                     %sSMART HEALTH MONITOR - ICU%s                     %s|%s\n",
        CYAN,
        RESET,
        BOLD,
        RESET,
        CYAN,
        RESET);

    printf("%s+=======================================================================+%s\n",
        CYAN,
        RESET);

    // TIME
    time_t now = time(NULL);

    struct tm *t =
        localtime(&now);

    printf("\n");

    printf("%sTime:%s %02d:%02d:%02d    %sCycle:%s %d\n\n",
        WHITE,
        RESET,
        t->tm_hour,
        t->tm_min,
        t->tm_sec,
        WHITE,
        RESET,
        p->tick);

    // STATUS
    if (any_crit) {

        printf("%s[ CRITICAL CONDITION ]%s\n\n",
            RED BOLD,
            RESET);

    } else if (any_warn) {

        printf("%s[ WARNING ]%s\n\n",
            YELLOW BOLD,
            RESET);

    } else {

        printf("%s[ ALL PARAMETERS NORMAL ]%s\n\n",
            GREEN BOLD,
            RESET);
    }

    // TABLE
    printf("%-20s %-12s %-15s %-10s\n",
        "Parameter",
        "Value",
        "Normal",
        "Status");

    printf("-------------------------------------------------------------------------\n");

    printf("%-20s %s%-12d%s %-15s %s%-10s%s\n",
        "Heart Rate",
        status_color(hr_crit, hr_warn),
        p->heart_rate,
        RESET,
        "60-100 bpm",
        status_color(hr_crit, hr_warn),
        status_text(hr_crit, hr_warn),
        RESET);

    printf("%-20s %s%-12d%s %-15s %s%-10s%s\n",
        "SpO2",
        status_color(spo2_crit, spo2_warn),
        p->spo2,
        RESET,
        ">=95 %%",
        status_color(spo2_crit, spo2_warn),
        status_text(spo2_crit, spo2_warn),
        RESET);

    printf("%-20s %s%-12.1f%s %-15s %s%-10s%s\n",
        "Temperature",
        status_color(temp_crit, temp_warn),
        p->temperature,
        RESET,
        "36.1-37.5 C",
        status_color(temp_crit, temp_warn),
        status_text(temp_crit, temp_warn),
        RESET);

    char bp[32];

    sprintf(bp,
            "%d/%d",
            p->systolic,
            p->diastolic);

    printf("%-20s %-12s %-15s %-10s\n",
        "Blood Pressure",
        bp,
        "90-140/60-90",
        "NORMAL");

    printf("%-20s %-12d %-15s %-10s\n",
        "Respiration",
        p->respiration,
        "12-20 /min",
        "NORMAL");

    printf("\n");

    const char *hr_color =
        hr_crit ? RED :
        (hr_warn ? YELLOW : GREEN);

    const char *spo2_color =
        spo2_crit ? RED :
        (spo2_warn ? YELLOW : CYAN);

    // HEART RATE GRAPH
    draw_graph(
        "Heart Rate Graph (bpm)",
        hr_color,
        p->hr_history,
        p->history_index,
        40,
        160
    );

    printf("\n");

    draw_graph(
        "SpO2 Graph (%%)",
        spo2_color,
        p->spo2_history,
        p->history_index,
        90,
        100
    );

    printf("\n");

    printf("%s[Ctrl+C to Exit]%s  Refresh every 1 second\n",
        WHITE,
        RESET);
}

// MAIN
int main() {

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    srand(time(NULL));

    Patient patient;

    init_patient(&patient);

    printf("%s%sStarting ICU Monitor...%s\n",
        CYAN,
        BOLD,
        RESET);

#ifdef _WIN32
    Sleep(1000);
#else
    sleep(1);
#endif

    while (1) {

        update_patient(&patient);

        display(&patient);

#ifdef _WIN32
        Sleep(1000);
#else
        sleep(1);
#endif
    }

    return 0;
}