#include "budget.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

double calc_total_amount(const ExpenseRecord *records, int count) {
    if (records == NULL || count <= 0) {
        return 0.0;
    }
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        sum += (records + i)->amount;
    }
    return sum;
}

double calc_total_recursive(const ExpenseRecord *records, int count, int index) {
    if (records == NULL || index < 0 || index >= count) {
        return 0.0;
    }
    return records[index].amount + calc_total_recursive(records, count, index + 1);
}

int get_top3_expenses(const ExpenseRecord *records, int count, ExpenseRecord top3[3]) {
    if (records == NULL || top3 == NULL || count <= 0) {
        return 0;
    }

    ExpenseRecord *copy = (ExpenseRecord *)malloc(sizeof(ExpenseRecord) * (size_t)count);
    if (copy == NULL) {
        return 0;
    }
    memcpy(copy, records, sizeof(ExpenseRecord) * (size_t)count);

    for (int i = 0; i < count - 1; i++) {
        int max_idx = i;
        for (int j = i + 1; j < count; j++) {
            if (copy[j].amount > copy[max_idx].amount) {
                max_idx = j;
            }
        }
        if (max_idx != i) {
            ExpenseRecord tmp = copy[i];
            copy[i] = copy[max_idx];
            copy[max_idx] = tmp;
        }
    }

    int limit = (count < 3) ? count : 3;
    for (int i = 0; i < limit; i++) {
        top3[i] = copy[i];
    }

    free(copy);
    return limit;
}

int check_budget_alert(double total, double monthly_budget) {
    if (monthly_budget <= 0.0) {
        return 0;
    }
    if (total > monthly_budget) {
        printf("\033[1;31m[Budget Alert] Total %.1f > Limit %.1f!\033[0m\n",
               total, monthly_budget);
        return 1;
    }
    printf("\033[1;32m[Budget OK] Total %.1f / Limit %.1f\033[0m\n",
           total, monthly_budget);
    return 0;
}

int export_to_csv(const char *csv_path, const ExpenseRecord *list, int count) {
    if (csv_path == NULL) {
        return 0;
    }
    FILE *fp = fopen(csv_path, "w");
    if (fp == NULL) {
        return 0;
    }

    fprintf(fp, "ID,Date,Category,Amount,Note\n");
    if (list != NULL && count > 0) {
        for (int i = 0; i < count; i++) {
            fprintf(fp, "%d,%s,%s,%.2f,%s\n",
                    list[i].id, list[i].date, list[i].category,
                    list[i].amount, list[i].note);
        }
    }
    fclose(fp);
    return 1;
}

double load_monthly_budget(const char *json_path) {
    const double default_budget = 5000.0;
    if (json_path == NULL) {
        return default_budget;
    }

    FILE *fp = fopen(json_path, "rb");
    if (fp == NULL) {
        save_monthly_budget(json_path, default_budget);
        return default_budget;
    }

    fseek(fp, 0, SEEK_END);
    long len = ftell(fp);
    rewind(fp);

    if (len <= 0) {
        fclose(fp);
        return default_budget;
    }

    char *data = (char *)malloc((size_t)len + 1);
    if (data == NULL) {
        fclose(fp);
        return default_budget;
    }
    size_t read_n = fread(data, 1, (size_t)len, fp);
    data[read_n] = '\0';
    fclose(fp);

    cJSON *root = cJSON_Parse(data);
    free(data);

    double budget = default_budget;
    if (root != NULL) {
        cJSON *item = cJSON_GetObjectItemCaseSensitive(root, "monthly_budget");
        if (cJSON_IsNumber(item) && item->valuedouble > 0.0) {
            budget = item->valuedouble;
        }
        cJSON_Delete(root);
    }
    return budget;
}

int save_monthly_budget(const char *json_path, double budget) {
    if (json_path == NULL || budget <= 0.0) {
        return 0;
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return 0;
    }
    cJSON_AddNumberToObject(root, "monthly_budget", budget);
    char *out = cJSON_Print(root);

    FILE *fp = fopen(json_path, "wb");
    int ok = 0;
    if (fp != NULL && out != NULL) {
        fputs(out, fp);
        fclose(fp);
        ok = 1;
    } else if (fp != NULL) {
        fclose(fp);
    }

    free(out);
    cJSON_Delete(root);
    return ok;
}