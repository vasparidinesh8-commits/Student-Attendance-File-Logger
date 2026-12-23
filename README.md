# Student Attendance File Logger

A C command-line project that loads student roll numbers and names from a roster file, lets an instructor mark daily attendance (`P`/`A`) in an array of `struct Attendance` entries, computes attendance percentages via pointer functions, persists cumulative totals across runs, and writes a dated report file.

## Features

- Loads student roll numbers and names from a CSV-style roster file (`roster.txt`), ignoring blank lines and `#` comments.
- Optionally restores cumulative counts (`attended` / `total`) from `attendance_state.csv` so multi-day attendance accumulates accurately.
- Validates instructor `P`/`A` input for each student in an `Attendance` array.
- Computes individual percentages and class average using pointer functions (`compute_percentage`, `update_all_percentages`, `mark_entry_status`).
- Saves a formatted, dated report (`attendance_report_YYYY-MM-DD.txt`) and updates `attendance_state.csv`.

## Project Structure

- `attendance_logger.c` — Main C source code.
- `roster.txt` — Sample student roster (`ROLL_NO,Student Name`).
- `attendance_state.csv` — Generated after running; stores cumulative attendance counts.
- `attendance_report_YYYY-MM-DD.txt` — Generated after running; dated attendance report.
- `README.md` — Project documentation.

## How to Compile and Run

```bash
gcc -Wall -Wextra -std=c11 attendance_logger.c -o attendance_logger
./attendance_logger
```

## Sample Input

`roster.txt`:

```text
26011CSEAI0001,Aarav Sharma
26011CSEAI0002,Diya Patel
26011CSEAI0019,Rohan Verma
```

Interactive session:

```text
Enter roster filename [default roster.txt]:
Enter report date (YYYY-MM-DD) [default 2026-12-23]:

Mark attendance for 3 students (P = Present, A = Absent):
[1/3] 26011CSEAI0001 - Aarav Sharma (P/A): P
[2/3] 26011CSEAI0002 - Diya Patel (P/A): A
[3/3] 26011CSEAI0019 - Rohan Verma (P/A): P
```

## Sample Output

Console:

```text
Class Attendance Average: 66.67%
Saved report to attendance_report_2026-12-23.txt
```

`attendance_report_2026-12-23.txt`:

```text
=================================================================
                  STUDENT ATTENDANCE REPORT
Date: 2026-12-23
=================================================================
Roll No          Name                     Status   Attended     Percent
-----------------------------------------------------------------
26011CSEAI0001   Aarav Sharma             Present     1/1       100.00%
26011CSEAI0002   Diya Patel               Absent      0/1         0.00%
26011CSEAI0019   Rohan Verma              Present     1/1       100.00%
-----------------------------------------------------------------
Total Students : 3
Present Today  : 2
Absent Today   : 1
Class Average  : 66.67%
=================================================================
```
