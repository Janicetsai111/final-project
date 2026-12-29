#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "budget.h"
#include "sqlite3.h"

#define DB_FILE "budget.db"
#define CONFIG_FILE "config.json"
#define CSV_FILE "export.csv"

static void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static int init_db(sqlite3 **db) {
    if (sqlite3_open(DB_FILE, db) != SQLITE_OK) {
        printf("Cannot open DB: %s\n", sqlite3_errmsg(*db));
        return 0;
    }
    const char *sql =
        "CREATE TABLE IF NOT EXISTS expenses ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "date TEXT NOT NULL,"
        "category TEXT NOT NULL,"
        "amount REAL NOT NULL,"
        "note TEXT);";
    char *err = NULL;
    if (sqlite3_exec(*db, sql, NULL, NULL, &err) != SQLITE_OK) {
        printf("SQL error: %s\n", err);
        sqlite3_free(err);
        return 0;
    }
    return 1;
}

static void add_expense(sqlite3 *db) {
    char date[16], category[32], note[64];
    double amount = 0.0;

    printf("Date (YYYY-MM-DD): ");
    if (scanf("%15s", date) != 1) { clear_input_buffer(); return; }
    clear_input_buffer();

    printf("Category (e.g. Food/Transport): ");
    if (scanf("%31s", category) != 1) { clear_input_buffer(); return; }
    clear_input_buffer();

    printf("Amount: ");
    if (scanf("%lf", &amount) != 1 || amount <= 0.0) {
        printf("Invalid amount!\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    printf("Note (no spaces or use _): ");
    if (scanf("%63s", note) != 1) { strcpy(note, "-"); }
    clear_input_buffer();

    const char *sql = "INSERT INTO expenses (date, category, amount, note) VALUES (?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, date, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, category, -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 3, amount);
        sqlite3_bind_text(stmt, 4, note, -1, SQLITE_STATIC);
        if (sqlite3_step(stmt) == SQLITE_DONE) {
            printf("Record saved!\n");
        } else {
            printf("Insert failed: %s\n", sqlite3_errmsg(db));
        }
    }
    sqlite3_finalize(stmt);
}

static ExpenseRecord *load_all_records(sqlite3 *db, int *out_count) {
    *out_count = 0;
    const char *count_sql = "SELECT COUNT(*) FROM expenses;";
    sqlite3_stmt *stmt = NULL;
    int total_rows = 0;

    if (sqlite3_prepare_v2(db, count_sql, -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            total_rows = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);

    if (total_rows <= 0) {
        return NULL;
    }

    ExpenseRecord *list = (ExpenseRecord *)malloc(sizeof(ExpenseRecord) * (size_t)total_rows);
    if (list == NULL) {
        return NULL;
    }

    const char *select_sql = "SELECT id, date, category, amount, note FROM expenses;";
    if (sqlite3_prepare_v2(db, select_sql, -1, &stmt, NULL) == SQLITE_OK) {
        int idx = 0;
        while (sqlite3_step(stmt) == SQLITE_ROW && idx < total_rows) {
            list[idx].id = sqlite3_column_int(stmt, 0);
            const unsigned char *d = sqlite3_column_text(stmt, 1);
            const unsigned char *cat = sqlite3_column_text(stmt, 2);
            const unsigned char *n = sqlite3_column_text(stmt, 4);
            snprintf(list[idx].date, sizeof(list[idx].date), "%s", d ? (const char *)d : "-");
            snprintf(list[idx].category, sizeof(list[idx].category), "%s", cat ? (const char *)cat : "-");
            list[idx].amount = sqlite3_column_double(stmt, 3);
            snprintf(list[idx].note, sizeof(list[idx].note), "%s", n ? (const char *)n : "-");
            idx++;
        }
        *out_count = idx;
    }
    sqlite3_finalize(stmt);
    return list;
}

static void show_summary(sqlite3 *db, double monthly_budget) {
    int count = 0;
    ExpenseRecord *records = load_all_records(db, &count);
    if (records == NULL || count == 0) {
        printf("No records found.\n");
        free(records);
        return;
    }

    double total_iter = calc_total_amount(records, count);
    double total_rec = calc_total_recursive(records, count, 0);

    printf("\n=== Expense Summary (%d records) ===\n", count);
    printf("Total (Loop/Pointer): %.1f\n", total_iter);
    printf("Total (Recursive)   : %.1f\n", total_rec);
    check_budget_alert(total_iter, monthly_budget);

    ExpenseRecord top3[3];
    int top_n = get_top3_expenses(records, count, top3);
    printf("\n--- Top %d Expenses ---\n", top_n);
    for (int i = 0; i < top_n; i++) {
        printf("%d. [%s] %s - %.1f (%s)\n",
               i + 1, top3[i].date, top3[i].category, top3[i].amount, top3[i].note);
    }
    free(records);
}

static void export_db_to_csv(sqlite3 *db) {
    int count = 0;
    ExpenseRecord *records = load_all_records(db, &count);
    if (export_to_csv(CSV_FILE, records, count)) {
        printf("Exported %d records to %s\n", count, CSV_FILE);
    } else {
        printf("Failed to export %s\n", CSV_FILE);
    }
    free(records);
}

int main(void) {
    sqlite3 *db = NULL;
    if (!init_db(&db)) {
        return 1;
    }

    double monthly_budget = load_monthly_budget(CONFIG_FILE);
    int choice = -1;

    while (choice != 0) {
        printf("\n==============================\n");
        printf(" Personal Budget CLI (Limit: %.1f)\n", monthly_budget);
        printf("==============================\n");
        printf("1. Add Expense\n");
        printf("2. View Summary & Top 3\n");
        printf("3. Set Monthly Budget (JSON)\n");
        printf("4. Export to CSV\n");
        printf("0. Exit\n");
        printf("Select: ");

        if (scanf("%d", &choice) != 1) {
            printf("Please enter a valid number.\n");
            clear_input_buffer();
            choice = -1;
            continue;
        }
        clear_input_buffer();

        switch (choice) {
            case 1:
                add_expense(db);
                break;
            case 2:
                show_summary(db, monthly_budget);
                break;
            case 3: {
                double new_b = 0.0;
                printf("New monthly budget: ");
                if (scanf("%lf", &new_b) == 1 && new_b > 0.0) {
                    monthly_budget = new_b;
                    if (save_monthly_budget(CONFIG_FILE, monthly_budget)) {
                        printf("Updated monthly budget to %.1f in %s\n", monthly_budget, CONFIG_FILE);
                    } else {
                        printf("Failed to write %s\n", CONFIG_FILE);
                    }
                } else {
                    printf("Invalid budget!\n");
                }
                clear_input_buffer();
                break;
            }
            case 4:
                export_db_to_csv(db);
                break;
            case 0:
                printf("Bye!\n");
                break;
            default:
                printf("Unknown option.\n");
                break;
        }
    }

    sqlite3_close(db);
    return 0;
}