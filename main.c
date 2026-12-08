#include <stdio.h>
#include <string.h>
#include "store.h"

int main(void) {
    char line[256], cmd[16];
    char filename[129], pid[16];
    int price;
    char cid[16];
    int qty;
    char A[16], B[16];
    int N, P;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (sscanf(line, "%15s", cmd) != 1)
            continue;

        if (strcmp(cmd, "IMPORT") == 0) {
            sscanf(line, "%*s %128s", filename);
            import_stock(filename);
        } else if (strcmp(cmd, "PRICE") == 0) {
            sscanf(line, "%*s %15s %d", pid, &price);
            set_price(pid, price);
        } else if (strcmp(cmd, "PROMO") == 0) {
            sscanf(line, "%*s %15s %d %15s %d", A, &N, B, &P);
            set_promo(A, N, B, P);
        } else if (strcmp(cmd, "QUERY") == 0) {
            sscanf(line, "%*s %15s", pid);
            query_product(pid);
        } else if (strcmp(cmd, "REPORT") == 0) {
            report();
        } else if (strcmp(cmd, "CART") == 0) {
            sscanf(line, "%*s %15s", cid);
            create_cart(cid);
        } else if (strcmp(cmd, "ADD") == 0) {
            sscanf(line, "%*s %15s %15s %d", cid, pid, &qty);
            add_to_cart(cid, pid, qty);
        } else if (strcmp(cmd, "CHECKOUT") == 0) {
            sscanf(line, "%*s %15s", cid);
            checkout(cid);
        } else if (strcmp(cmd, "SAVE") == 0) {
            sscanf(line, "%*s %128s", filename);
            save_store(filename);
        } else if (strcmp(cmd, "LOAD") == 0) {
            sscanf(line, "%*s %128s", filename);
            load_store(filename);
        } else if (strcmp(cmd, "QUIT") == 0) {
            free_store();
            printf("BYE\n");
            return 0;
        }
    }

    free_store();
    return 0;
}
