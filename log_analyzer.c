/*
 * System Log Analyzer & Incident Monitoring Tool
 * Build: gcc -std=c11 -Wall -Wextra -pedantic -O2 log_analyzer.c -o log_analyzer
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 1024
#define MAX_TIMESTAMP 20
#define MAX_SEVERITY 8
#define MAX_MESSAGE 900

typedef enum { INFO, WARNING, ERROR, UNKNOWN } Severity;

typedef struct LogEntry {
    char timestamp[MAX_TIMESTAMP];       /* YYYY-MM-DD HH:MM:SS */
    Severity severity;
    char message[MAX_MESSAGE];
    unsigned long line_number;
    struct LogEntry *next;
} LogEntry;

typedef struct {
    LogEntry *head;
    size_t total, info_count, warning_count, error_count, invalid_count;
} LogStore;

typedef struct ErrorFrequency {
    char *message;
    size_t count;
    struct ErrorFrequency *next;
} ErrorFrequency;

static void trim_newline(char *text) {
    size_t length = strlen(text);
    while (length && (text[length - 1] == '\n' || text[length - 1] == '\r'))
        text[--length] = '\0';
}

static int equals_ignore_case(const char *left, const char *right) {
    while (*left && *right) {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right)) return 0;
        ++left; ++right;
    }
    return *left == '\0' && *right == '\0';
}

static int contains_ignore_case(const char *text, const char *term) {
    size_t term_length = strlen(term);
    if (!term_length) return 1;
    for (; *text; ++text) {
        size_t i;
        for (i = 0; i < term_length && text[i] &&
             tolower((unsigned char)text[i]) == tolower((unsigned char)term[i]); ++i) {}
        if (i == term_length) return 1;
    }
    return 0;
}

static const char *severity_name(Severity severity) {
    switch (severity) {
        case INFO: return "INFO";
        case WARNING: return "WARNING";
        case ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

static Severity parse_severity(const char *text) {
    if (equals_ignore_case(text, "INFO")) return INFO;
    if (equals_ignore_case(text, "WARNING") || equals_ignore_case(text, "WARN")) return WARNING;
    if (equals_ignore_case(text, "ERROR")) return ERROR;
    return UNKNOWN;
}

/* Expected input: YYYY-MM-DD HH:MM:SS [LEVEL] Message */
static int parse_log_line(const char *line, LogEntry *entry, unsigned long line_number) {
    char copy[MAX_LINE], level[MAX_SEVERITY] = {0};
    char *open_bracket, *close_bracket, *message;
    size_t timestamp_length;

    strncpy(copy, line, sizeof(copy) - 1);
    copy[sizeof(copy) - 1] = '\0';
    trim_newline(copy);
    if (!copy[0]) return 0;

    open_bracket = strchr(copy, '[');
    close_bracket = open_bracket ? strchr(open_bracket, ']') : NULL;
    if (!open_bracket || !close_bracket || close_bracket == open_bracket + 1) return 0;
    timestamp_length = (size_t)(open_bracket - copy);
    while (timestamp_length && isspace((unsigned char)copy[timestamp_length - 1])) --timestamp_length;
    if (timestamp_length != 19 || timestamp_length >= sizeof(entry->timestamp)) return 0;

    memcpy(entry->timestamp, copy, timestamp_length);
    entry->timestamp[timestamp_length] = '\0';
    if (sscanf(open_bracket + 1, "%7[^]]", level) != 1) return 0;
    entry->severity = parse_severity(level);
    if (entry->severity == UNKNOWN) return 0;

    message = close_bracket + 1;
    while (isspace((unsigned char)*message)) ++message;
    if (!*message) return 0;
    strncpy(entry->message, message, sizeof(entry->message) - 1);
    entry->message[sizeof(entry->message) - 1] = '\0';
    entry->line_number = line_number;
    entry->next = NULL;
    return 1;
}

static void free_store(LogStore *store) {
    LogEntry *current = store->head;
    while (current) {
        LogEntry *next = current->next;
        free(current);
        current = next;
    }
    memset(store, 0, sizeof(*store));
}

static void append_entry(LogStore *store, LogEntry *entry) {
    LogEntry **cursor = &store->head;
    while (*cursor) cursor = &(*cursor)->next;
    *cursor = entry;
    ++store->total;
    if (entry->severity == INFO) ++store->info_count;
    else if (entry->severity == WARNING) ++store->warning_count;
    else if (entry->severity == ERROR) ++store->error_count;
}

static int load_logs(LogStore *store, const char *filename) {
    FILE *file = fopen(filename, "r");
    char line[MAX_LINE];
    unsigned long line_number = 0;
    if (!file) { perror("Unable to open log file"); return 0; }
    free_store(store);
    while (fgets(line, sizeof(line), file)) {
        LogEntry *entry;
        ++line_number;
        entry = malloc(sizeof(*entry));
        if (!entry) { fprintf(stderr, "Out of memory.\n"); fclose(file); return 0; }
        if (parse_log_line(line, entry, line_number)) append_entry(store, entry);
        else { ++store->invalid_count; free(entry); }
    }
    fclose(file);
    printf("Loaded %zu valid entries (%zu malformed/ignored).\n", store->total, store->invalid_count);
    return 1;
}

static void print_entry(const LogEntry *entry) {
    printf("%s [%-7s] %s (line %lu)\n", entry->timestamp, severity_name(entry->severity),
           entry->message, entry->line_number);
}

static void display_summary(const LogStore *store) {
    printf("\n--- Incident Summary ---\n");
    printf("Valid entries : %zu\nINFO          : %zu\nWARNING       : %zu\nERROR         : %zu\nIgnored lines : %zu\n",
           store->total, store->info_count, store->warning_count, store->error_count, store->invalid_count);
    if (store->total)
        printf("Error rate    : %.2f%%\n", (100.0 * store->error_count) / store->total);
}

static void list_entries(const LogStore *store, Severity filter) {
    const LogEntry *current = store->head;
    size_t found = 0;
    while (current) {
        if (filter == UNKNOWN || current->severity == filter) { print_entry(current); ++found; }
        current = current->next;
    }
    printf("%zu entr%s found.\n", found, found == 1 ? "y" : "ies");
}

static void search_keyword(const LogStore *store, const char *keyword) {
    const LogEntry *current = store->head;
    size_t found = 0;
    while (current) {
        if (contains_ignore_case(current->message, keyword)) { print_entry(current); ++found; }
        current = current->next;
    }
    printf("%zu matching entr%s.\n", found, found == 1 ? "y" : "ies");
}

static void search_date(const LogStore *store, const char *date) {
    const LogEntry *current = store->head;
    size_t found = 0;
    while (current) {
        if (strncmp(current->timestamp, date, 10) == 0) { print_entry(current); ++found; }
        current = current->next;
    }
    printf("%zu entr%s on %s.\n", found, found == 1 ? "y" : "ies", date);
}

static void free_frequencies(ErrorFrequency *head) {
    while (head) { ErrorFrequency *next = head->next; free(head->message); free(head); head = next; }
}

static ErrorFrequency *build_error_frequencies(const LogStore *store) {
    const LogEntry *entry;
    ErrorFrequency *head = NULL;
    for (entry = store->head; entry; entry = entry->next) {
        ErrorFrequency *item;
        if (entry->severity != ERROR) continue;
        for (item = head; item && strcmp(item->message, entry->message); item = item->next) {}
        if (item) ++item->count;
        else {
            item = calloc(1, sizeof(*item));
            if (!item) { free_frequencies(head); return NULL; }
            item->message = malloc(strlen(entry->message) + 1);
            if (!item->message) { free(item); free_frequencies(head); return NULL; }
            strcpy(item->message, entry->message);
            item->count = 1; item->next = head; head = item;
        }
    }
    return head;
}

static int compare_frequency(const void *a, const void *b) {
    const ErrorFrequency *left = *(const ErrorFrequency * const *)a;
    const ErrorFrequency *right = *(const ErrorFrequency * const *)b;
    if (right->count != left->count) return right->count > left->count ? 1 : -1;
    return strcmp(left->message, right->message);
}

static void report_recurring_errors(const LogStore *store) {
    ErrorFrequency *head = build_error_frequencies(store), *item;
    ErrorFrequency **items;
    size_t count = 0, i = 0;
    for (item = head; item; item = item->next) ++count;
    if (!count) { printf("No errors recorded.\n"); return; }
    items = malloc(count * sizeof(*items));
    if (!items) { free_frequencies(head); fprintf(stderr, "Out of memory.\n"); return; }
    for (item = head; item; item = item->next) items[i++] = item;
    qsort(items, count, sizeof(*items), compare_frequency);
    printf("\n--- Error Frequency Report ---\n");
    for (i = 0; i < count; ++i) printf("%zu occurrence(s): %s\n", items[i]->count, items[i]->message);
    free(items); free_frequencies(head);
}

static void sort_by_timestamp(LogStore *store) {
    LogEntry *sorted = NULL;
    while (store->head) {
        LogEntry *node = store->head, **position = &sorted;
        store->head = node->next;
        while (*position && strcmp((*position)->timestamp, node->timestamp) <= 0) position = &(*position)->next;
        node->next = *position; *position = node;
    }
    store->head = sorted;
    puts("Entries sorted chronologically.");
}

static int write_report(const LogStore *store, const char *filename) {
    FILE *file = fopen(filename, "w");
    const LogEntry *entry;
    if (!file) { perror("Unable to create report"); return 0; }
    fprintf(file, "SYSTEM LOG ANALYSIS REPORT\n==========================\n\n");
    fprintf(file, "Total valid entries: %zu\nINFO: %zu\nWARNING: %zu\nERROR: %zu\nIgnored malformed lines: %zu\n\n",
            store->total, store->info_count, store->warning_count, store->error_count, store->invalid_count);
    fprintf(file, "ERROR ENTRIES\n-------------\n");
    for (entry = store->head; entry; entry = entry->next)
        if (entry->severity == ERROR) fprintf(file, "%s [ERROR] %s\n", entry->timestamp, entry->message);
    fclose(file);
    printf("Report written to %s\n", filename);
    return 1;
}

static void read_input(const char *prompt, char *buffer, size_t capacity) {
    printf("%s", prompt);
    if (fgets(buffer, (int)capacity, stdin)) trim_newline(buffer);
    else buffer[0] = '\0';
}

static void show_menu(void) {
    puts("\n========== SYSTEM LOG ANALYZER ==========");
    puts("1. Load/reload a log file");
    puts("2. Show severity summary");
    puts("3. List all entries");
    puts("4. Filter by severity");
    puts("5. Search messages by keyword");
    puts("6. Search entries by date (YYYY-MM-DD)");
    puts("7. Show recurring errors");
    puts("8. Sort entries by timestamp");
    puts("9. Generate text report");
    puts("0. Exit");
}

int main(void) {
    LogStore store = {0};
    char input[MAX_LINE];
    puts("System Log Analyzer & Incident Monitoring Tool");
    puts("Log format: YYYY-MM-DD HH:MM:SS [INFO|WARNING|ERROR] Message");
    for (;;) {
        show_menu(); read_input("Choose an option: ", input, sizeof(input));
        switch (atoi(input)) {
            case 1: read_input("Log filename: ", input, sizeof(input)); if (input[0]) load_logs(&store, input); break;
            case 2: display_summary(&store); break;
            case 3: list_entries(&store, UNKNOWN); break;
            case 4: read_input("Severity (INFO, WARNING, ERROR): ", input, sizeof(input));
                    if (parse_severity(input) == UNKNOWN) puts("Invalid severity."); else list_entries(&store, parse_severity(input)); break;
            case 5: read_input("Keyword: ", input, sizeof(input)); search_keyword(&store, input); break;
            case 6: read_input("Date (YYYY-MM-DD): ", input, sizeof(input));
                    if (strlen(input) != 10) puts("Use YYYY-MM-DD."); else search_date(&store, input); break;
            case 7: report_recurring_errors(&store); break;
            case 8: sort_by_timestamp(&store); break;
            case 9: read_input("Report filename [analysis_report.txt]: ", input, sizeof(input));
                    write_report(&store, input[0] ? input : "analysis_report.txt"); break;
            case 0: free_store(&store); puts("Goodbye."); return 0;
            default: puts("Please enter a number from 0 to 9.");
        }
    }
}
