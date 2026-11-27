# System Log Analyzer & Incident Monitoring Tool (C)

An interview-ready, menu-driven C project for reading system logs, identifying incidents, and producing a concise report.

## Features

- Reads timestamped log files using file handling and dynamic memory allocation
- Categorizes **INFO**, **WARNING**, and **ERROR** entries
- Displays severity counts and error rate
- Keyword and date-based search (case-insensitive keyword matching)
- Detects repeated error messages and ranks them by frequency
- Sorts linked-list entries chronologically
- Generates a structured text report containing the summary and all error entries
- Ignores malformed lines safely and reports their count

## Data structures and C concepts

| Requirement | Implementation |
|---|---|
| Structures | `LogEntry`, `LogStore`, `ErrorFrequency` |
| Linked lists / pointers | Dynamically allocated log nodes and error-frequency nodes |
| Arrays | Fixed-size safe buffers for timestamps, levels, and messages |
| Dynamic memory | `malloc`, `calloc`, `free` |
| Searching | Linear keyword/date/severity searches |
| Sorting | Insertion sort on linked-list timestamps; `qsort` for recurring errors |
| File handling | `fopen`, `fgets`, `fprintf`, `fclose` |

## Build and run

With GCC (MinGW, Linux, or macOS):

```sh
gcc -std=c11 -Wall -Wextra -pedantic -O2 log_analyzer.c -o log_analyzer
./log_analyzer
```

On Windows PowerShell, run:

```powershell
.\log_analyzer.exe
```

You may also run `make` where GNU Make is available.

For Windows, double-click or run `build.bat`; it detects either GCC or the Visual Studio C compiler.

## Log input format

```text
YYYY-MM-DD HH:MM:SS [INFO] Message
YYYY-MM-DD HH:MM:SS [WARNING] Message
YYYY-MM-DD HH:MM:SS [ERROR] Message
```

Use `sample.log` when prompted for a filename to try the application. It intentionally contains repeated database-timeout errors, so menu option 7 demonstrates incident-frequency detection.

## Suggested interview walkthrough

1. Load `sample.log`.
2. Choose option 2 to explain the severity dashboard.
3. Choose option 7 to show that **Database connection timeout** is the primary recurring incident.
4. Choose option 5 and search `database`, then option 6 and search `2026-10-31`.
5. Choose option 9 to create `analysis_report.txt`.

## Complexity

- Loading/searching/filtering: **O(n)**
- Sorting log entries: **O(n²)** via linked-list insertion sort; this keeps the pointer-based implementation easy to explain in an interview.
- Recurring-error grouping: **O(e × u)**, where `e` is error entries and `u` is unique messages; report ordering uses **O(u log u)** `qsort`.
