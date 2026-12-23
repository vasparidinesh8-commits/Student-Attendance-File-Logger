#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX_STUDENTS 200
#define ROLL_LEN 32
#define NAME_LEN 100
#define LINE_LEN 256

typedef struct {
    char roll_no[ROLL_LEN];
    char name[NAME_LEN];
    int classes_attended;
    int total_classes;
    int present_today;      /* 1 = Present, 0 = Absent */
    double percentage;      /* Computed via pointer function */
} Attendance;

/* Trim leading and trailing whitespace in place */
static void trim_whitespace(char *str) {
    size_t len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[--len] = '\0';
    }
    size_t start = 0;
    while (str[start] != '\0' && isspace((unsigned char)str[start])) {
        start++;
    }
    if (start > 0) {
        memmove(str, str + start, strlen(str + start) + 1);
    }
}

/* Pointer function: computes attendance percentage for one entry */
double compute_percentage(const Attendance *entry) {
    if (entry == NULL || entry->total_classes <= 0) {
        return 0.0;
    }
    return ((double)entry->classes_attended / (double)entry->total_classes) * 100.0;
}

/* Pointer function: updates percentages for all entries and writes class average */
void update_all_percentages(Attendance *records, int count, double *class_average) {
    if (records == NULL || count <= 0) {
        if (class_average != NULL) {
            *class_average = 0.0;
        }
        return;
    }

    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        Attendance *ptr = records + i;
        ptr->percentage = compute_percentage(ptr);
        sum += ptr->percentage;
    }

    if (class_average != NULL) {
        *class_average = sum / (double)count;
    }
}

/* Pointer function: marks present/absent for a single Attendance record */
void mark_entry_status(Attendance *entry, char status) {
    if (entry == NULL) {
        return;
    }
    char upper = (char)toupper((unsigned char)status);
    entry->present_today = (upper == 'P') ? 1 : 0;
    entry->total_classes += 1;
    if (entry->present_today) {
        entry->classes_attended += 1;
    }
    entry->percentage = compute_percentage(entry);
}

/* Loads roll numbers and names from roster file (format: ROLL_NO,Student Name) */
int load_roster(const char *filename, Attendance *records, int max_records) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        perror("Error opening roster file");
        return -1;
    }

    char line[LINE_LEN];
    int count = 0;

    while (count < max_records && fgets(line, sizeof(line), fp) != NULL) {
        trim_whitespace(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        char *comma = strchr(line, ',');
        if (comma == NULL) {
            continue;
        }

        *comma = '\0';
        char *roll_ptr = line;
        char *name_ptr = comma + 1;

        trim_whitespace(roll_ptr);
        trim_whitespace(name_ptr);

        if (roll_ptr[0] == '\0' || name_ptr[0] == '\0') {
            continue;
        }

        Attendance *curr = records + count;
        memset(curr, 0, sizeof(*curr));
        snprintf(curr->roll_no, ROLL_LEN, "%s", roll_ptr);
        snprintf(curr->name, NAME_LEN, "%s", name_ptr);
        count++;
    }

    fclose(fp);
    return count;
}

/* Optional: loads cumulative counts from previous state file if present */
void load_previous_state(const char *state_file, Attendance *records, int count) {
    FILE *fp = fopen(state_file, "r");
    if (fp == NULL) {
        return; /* First run is fine */
    }

    char line[LINE_LEN];
    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_whitespace(line);
        if (line[0] == '\0' || strncmp(line, "roll_no,", 8) == 0) {
            continue;
        }

        char roll[ROLL_LEN];
        int attended = 0;
        int total = 0;

        char *c1 = strchr(line, ',');
        if (c1 == NULL) continue;
        *c1 = '\0';
        snprintf(roll, ROLL_LEN, "%s", line);
        trim_whitespace(roll);

        char *c2 = strchr(c1 + 1, ',');
        if (c2 == NULL) continue;
        if (sscanf(c2 + 1, "%d,%d", &attended, &total) != 2) {
            /* Fallback if state format is roll,attended,total */
            if (sscanf(c1 + 1, "%d,%d", &attended, &total) != 2) {
                continue;
            }
        }

        for (int i = 0; i < count; i++) {
            if (strcmp(records[i].roll_no, roll) == 0) {
                records[i].classes_attended = attended;
                records[i].total_classes = total;
                records[i].percentage = compute_percentage(&records[i]);
                break;
            }
        }
    }

    fclose(fp);
}

/* Saves updated cumulative counts for future sessions */
int save_state(const char *state_file, const Attendance *records, int count) {
    FILE *fp = fopen(state_file, "w");
    if (fp == NULL) {
        perror("Error saving attendance state");
        return -1;
    }

    fprintf(fp, "roll_no,name,attended,total\n");
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s,%s,%d,%d\n",
                records[i].roll_no,
                records[i].name,
                records[i].classes_attended,
                records[i].total_classes);
    }

    fclose(fp);
    return 0;
}

/* Gets today's date string (YYYY-MM-DD) or uses user override */
void get_date_string(char *buf, size_t size) {
    char input[32];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char default_date[32] = "2026-12-23";

    if (tm_info != NULL) {
        strftime(default_date, sizeof(default_date), "%Y-%m-%d", tm_info);
    }

    printf("Enter report date (YYYY-MM-DD) [default %s]: ", default_date);
    if (fgets(input, sizeof(input), stdin) != NULL) {
        trim_whitespace(input);
        if (input[0] != '\0') {
            snprintf(buf, size, "%s", input);
            return;
        }
    }
    snprintf(buf, size, "%s", default_date);
}

/* Writes dated attendance report to attendance_report_<DATE>.txt */
int save_report(const char *date_str, const Attendance *records, int count, double class_avg) {
    char filename[128];
    snprintf(filename, sizeof(filename), "attendance_report_%s.txt", date_str);

    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        perror("Error creating attendance report file");
        return -1;
    }

    int present_count = 0;
    for (int i = 0; i < count; i++) {
        if (records[i].present_today) {
            present_count++;
        }
    }

    fprintf(fp, "=================================================================\n");
    fprintf(fp, "                  STUDENT ATTENDANCE REPORT\n");
    fprintf(fp, "Date: %s\n", date_str);
    fprintf(fp, "=================================================================\n");
    fprintf(fp, "%-16s %-24s %-8s %-12s %-10s\n",
            "Roll No", "Name", "Status", "Attended", "Percent");
    fprintf(fp, "-----------------------------------------------------------------\n");

    for (int i = 0; i < count; i++) {
        const Attendance *r = records + i;
        fprintf(fp, "%-16s %-24s %-8s %4d/%-7d %6.2f%%\n",
                r->roll_no,
                r->name,
                r->present_today ? "Present" : "Absent",
                r->classes_attended,
                r->total_classes,
                r->percentage);
    }

    fprintf(fp, "-----------------------------------------------------------------\n");
    fprintf(fp, "Total Students : %d\n", count);
    fprintf(fp, "Present Today  : %d\n", present_count);
    fprintf(fp, "Absent Today   : %d\n", count - present_count);
    fprintf(fp, "Class Average  : %.2f%%\n", class_avg);
    fprintf(fp, "=================================================================\n");

    fclose(fp);
    printf("Saved report to %s\n", filename);
    return 0;
}

int main(void) {
    char roster_file[128] = "roster.txt";
    const char *state_file = "attendance_state.csv";
    char input[128];

    printf("Enter roster filename [default roster.txt]: ");
    if (fgets(input, sizeof(input), stdin) != NULL) {
        trim_whitespace(input);
        if (input[0] != '\0') {
            snprintf(roster_file, sizeof(roster_file), "%s", input);
        }
    }

    Attendance records[MAX_STUDENTS];
    int count = load_roster(roster_file, records, MAX_STUDENTS);
    if (count <= 0) {
        fprintf(stderr, "No valid student records loaded. Check %s.\n", roster_file);
        return 1;
    }

    load_previous_state(state_file, records, count);

    char date_str[32];
    get_date_string(date_str, sizeof(date_str));

    printf("\nMark attendance for %d students (P = Present, A = Absent):\n", count);
    for (int i = 0; i < count; i++) {
        Attendance *curr = records + i;
        char status = 'A';

        while (1) {
            printf("[%d/%d] %s - %s (P/A): ",
                   i + 1, count, curr->roll_no, curr->name);
            if (fgets(input, sizeof(input), stdin) == NULL) {
                status = 'A';
                break;
            }
            trim_whitespace(input);
            if (strlen(input) == 1 &&
                (toupper((unsigned char)input[0]) == 'P' ||
                 toupper((unsigned char)input[0]) == 'A')) {
                status = input[0];
                break;
            }
            printf("Invalid input. Please enter 'P' or 'A'.\n");
        }

        mark_entry_status(curr, status);
    }

    double class_avg = 0.0;
    update_all_percentages(records, count, &class_avg);

    printf("\nClass Attendance Average: %.2f%%\n", class_avg);

    if (save_report(date_str, records, count, class_avg) != 0) {
        return 1;
    }
    if (save_state(state_file, records, count) != 0) {
        return 1;
    }

    return 0;
}
