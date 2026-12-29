// storage.c
#include <stdio.h>
#include <string.h>
#include "sqlite3.h"
#include "budget.h"

static sqlite3 *g_db = NULL;

// 1. 初始化資料庫與建表
int db_init(const char *db_path) {
    if (sqlite3_open(db_path, &g_db) != SQLITE_OK) {
        printf("無法開啟資料庫: %s\n", sqlite3_errmsg(g_db));
        return -1;
    }
    const char *sql =
        "CREATE TABLE IF NOT EXISTS expenses ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "date TEXT NOT NULL,"
        "category TEXT NOT NULL,"
        "amount REAL NOT NULL,"
        "note TEXT);";
    char *err = NULL;
    if (sqlite3_exec(g_db, sql, NULL, NULL, &err) != SQLITE_OK) {
        printf("建表失敗: %s\n", err);
        sqlite3_free(err);
        return -1;
    }
    return 0;
}

// 2. 新增一筆紀錄（用 prepare 參數化查詢，避免字串拼接出錯）
int db_add_record(const ExpenseRecord *rec) {
    const char *sql = "INSERT INTO expenses (date, category, amount, note) VALUES (?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;

    sqlite3_bind_text(stmt, 1, rec->date, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, rec->category, -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 3, rec->amount);
    sqlite3_bind_text(stmt, 4, rec->note, -1, SQLITE_STATIC);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE) ? 0 : -1;
}

// 3. 讀取全部紀錄到陣列（回傳實際筆數）
int db_load_all(ExpenseRecord *out_list, int max_count) {
    const char *sql = "SELECT id, date, category, amount, note FROM expenses ORDER BY id ASC;";
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;

    int count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && count < max_count) {
        out_list[count].id = sqlite3_column_int(stmt, 0);
        snprintf(out_list[count].date, sizeof(out_list[count].date), "%s", (const char *)sqlite3_column_text(stmt, 1));
        snprintf(out_list[count].category, sizeof(out_list[count].category), "%s", (const char *)sqlite3_column_text(stmt, 2));
        out_list[count].amount = sqlite3_column_double(stmt, 3);
        const unsigned char *note = sqlite3_column_text(stmt, 4);
        snprintf(out_list[count].note, sizeof(out_list[count].note), "%s", note ? (const char *)note : "");
        count++;
    }
    sqlite3_finalize(stmt);
    return count;
}

// 4. 匯出成 CSV（課堂檔案讀寫技術）
// int export_to_csv(const char *csv_path, const ExpenseRecord *list, int count) {
//     FILE *fp = fopen(csv_path, "w");
//     if (!fp) return -1;
//     fprintf(fp, "ID,Date,Category,Amount,Note\n");
//     for (int i = 0; i < count; i++) {
//         fprintf(fp, "%d,%s,%s,%.2f,%s\n",
//                 list[i].id, list[i].date, list[i].category, list[i].amount, list[i].note);
//     }
//     fclose(fp);
//     return 0;
// }
