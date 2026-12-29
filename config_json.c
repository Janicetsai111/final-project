// config_json.c
#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "budget.h"

// 寫入預算設定到 JSON
// int save_monthly_budget(const char *json_path, double budget) {
//     cJSON *root = cJSON_CreateObject();
//     cJSON_AddNumberToObject(root, "monthly_budget", budget);
// 
//     char *rendered = cJSON_Print(root);
//     FILE *fp = fopen(json_path, "w");
//     if (!fp) {
//         free(rendered);
//         cJSON_Delete(root);
//         return -1;
//     }
//     fprintf(fp, "%s\n", rendered);
//     fclose(fp);
//     free(rendered);
//     cJSON_Delete(root);
//     return 0;
// }
// 
// // 讀取預算設定（檔案不存在或格式壞掉時，自動建立預設值 10000）
// double load_monthly_budget(const char *json_path) {
//     FILE *fp = fopen(json_path, "r");
//     if (!fp) {
//         save_monthly_budget(json_path, 10000.0);
//         return 10000.0;
//     }
//     fseek(fp, 0, SEEK_END);
//     long len = ftell(fp);
//     fseek(fp, 0, SEEK_SET);
// 
//     char *buf = (char *)malloc(len + 1);
//     fread(buf, 1, len, fp);
//     buf[len] = '\0';
//     fclose(fp);
// 
//     cJSON *root = cJSON_Parse(buf);
//     free(buf);
//     if (!root) {
//         save_monthly_budget(json_path, 10000.0);
//         return 10000.0;
//     }
// 
//     cJSON *item = cJSON_GetObjectItemCaseSensitive(root, "monthly_budget");
//     double budget = cJSON_IsNumber(item) ? item->valuedouble : 10000.0;
//     cJSON_Delete(root);
//     return budget;
// }
