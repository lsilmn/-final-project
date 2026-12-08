#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

static Product *products = NULL;
static int next_batch_id = 1;
static int revenue = 0, cogs = 0, gift_cost = 0;
static Cart carts[MAX_CARTS];
static Promotion promo = {0};

// Find an existing product.
static Product *find_product(const char *pid) {
    Product *p = products;
    while (p != NULL) {
        if (strcmp(p->id, pid) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

// Create a product and insert it in ID order.
static Product *create_product(const char *pid, const char *name) {
    Product *p = malloc(sizeof(Product));
    if (p == NULL) exit(EXIT_FAILURE);

    strcpy(p->id, pid);
    strcpy(p->name, name);
    p->price = -1;
    p->head = NULL;
    p->tail = NULL;

    Product *prev = NULL;
    Product *cur = products;
    while (cur != NULL && strcmp(cur->id, pid) < 0) {
        prev = cur;
        cur = cur->next;
    }
    p->next = cur;
    if (prev == NULL)
        products = p;
    else
        prev->next = p;
    return p;
}

// Append a batch with an explicit ID (used by IMPORT and LOAD).
static void append_batch(Product *p, int id, int qty, int cost) {
    Batch *b = malloc(sizeof(Batch));
    if (b == NULL) exit(EXIT_FAILURE);

    b->id = id;
    b->qty = qty;
    b->cost = cost;
    b->next = NULL;

    if (p->tail == NULL)
        p->head = b;
    else
        p->tail->next = b;
    p->tail = b;
}

// IMPORT assigns the next global batch ID.
static void add_batch(Product *p, int qty, int cost) {
    append_batch(p, next_batch_id++, qty, cost);
}

// IMPORT
void import_stock(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    char line[256];
    int count = 0;
    // A directory may open as a stream on Linux, but cannot be read.
    if (fgets(line, sizeof line, fp) == NULL) {
        fclose(fp);
        printf("ERR FILE_OPEN\n");
        return;
    }
    do {
        char *s1 = strstr(line, "###");
        char *s2 = strstr(s1 + 3, "@@@");
        char *s3 = strstr(s2 + 3, "&&&");

        *s1 = '\0';
        *s2 = '\0';
        *s3 = '\0';

        char *pid = line;
        char *name = s1 + 3;
        int qty = atoi(s2 + 3);
        int cost = atoi(s3 + 3);

        Product *p = find_product(pid);
        if (p == NULL)
            p = create_product(pid, name);
        add_batch(p, qty, cost);
        count++;
    } while (fgets(line, sizeof line, fp) != NULL);
    fclose(fp);
    printf("OK IMPORT %d\n", count);
}

// PRICE
void set_price(const char *pid, int price) {
    Product *p = find_product(pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    p->price = price;
    printf("OK PRICE %s %d\n", pid, price);
}

static int get_stock(const Product *p) {
    int stock = 0;
    for (const Batch *b = p->head; b != NULL; b = b->next)
        stock += b->qty;
    return stock;
}

// CHECKOUT only needs to know whether the requested quantity is available.
static int has_stock(const Product *p, int qty) {
    for (const Batch *b = p->head; b != NULL; b = b->next) {
        if (b->qty >= qty)
            return 1;
        qty -= b->qty;
    }
    return 0;
}

// QUERY
void query_product(const char *pid) {
    Product *p = find_product(pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    printf("QUERY %s %s price=", p->id, p->name);
    if (p->price == -1)
        printf("none");
    else
        printf("%d", p->price);
    printf(" stock=%d\n", get_stock(p));

    for (Batch *b = p->head; b != NULL; b = b->next)
        printf("  #%d qty=%d cost=%d\n", b->id, b->qty, b->cost);
}

// REPORT
void report(void) {
    printf("REPORT\n");
    for (Product *p = products; p != NULL; p = p->next) {
        int stock = 0, value = 0;
        for (Batch *b = p->head; b != NULL; b = b->next) {
            stock += b->qty;
            value += b->qty * b->cost;
        }
        if (stock > 0)
            printf("  %s stock=%d value=%d\n", p->id, stock, value);
    }
    printf("REVENUE %d\n", revenue);
    printf("COGS %d\n", cogs);
    printf("GIFTCOST %d\n", gift_cost);
    printf("PROFIT %d\n", revenue - cogs - gift_cost);
}

// Find an open cart.
static Cart *find_cart(const char *cid) {
    for (int i = 0; i < MAX_CARTS; i++) {
        if (carts[i].active && strcmp(carts[i].id, cid) == 0)
            return &carts[i];
    }
    return NULL;
}

// CART: reuse an inactive slot.
void create_cart(const char *cid) {
    for (int i = 0; i < MAX_CARTS; i++) {
        if (!carts[i].active) {
            strcpy(carts[i].id, cid);
            carts[i].active = 1;
            carts[i].count = 0;
            printf("OK CART %s\n", cid);
            return;
        }
    }
}

// ADD: keep cart items sorted by product ID.
void add_to_cart(const char *cid, const char *pid, int qty) {
    Cart *c = find_cart(cid);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    Product *p = find_product(pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    int i = 0;
    while (i < c->count && strcmp(c->items[i].product->id, pid) < 0)
        i++;

    if (i < c->count && c->items[i].product == p) {
        c->items[i].qty += qty;
    } else {
        for (int j = c->count; j > i; j--)
            c->items[j] = c->items[j - 1];
        c->items[i].product = p;
        c->items[i].qty = qty;
        c->count++;
    }

    printf("OK ADD %s %s %d\n", cid, pid, c->items[i].qty);
}

// Take stock from the oldest batches, after checking availability.
static int take_fifo(Product *p, int qty) {
    int cost = 0;

    while (qty > 0) {
        Batch *b = p->head;
        int take = (qty < b->qty) ? qty : b->qty;

        cost += take * b->cost;
        b->qty -= take;
        qty -= take;

        if (b->qty == 0) {
            p->head = b->next;
            if (p->head == NULL)
                p->tail = NULL;
            free(b);
        }
    }
    return cost;
}

// PROMO: replace the current promotion.
void set_promo(const char *A, int N, const char *B, int P) {
    promo.active = 1;
    strcpy(promo.A, A);
    promo.N = N;
    strcpy(promo.B, B);
    promo.P = P;
    printf("OK PROMO\n");
}

// Check the threshold using the cart's final quantity of product A.
static int promotion_applies(const Cart *c) {
    if (!promo.active)
        return 0;

    for (int i = 0; i < c->count; i++) {
        if (strcmp(c->items[i].product->id, promo.A) == 0)
            return c->items[i].qty >= promo.N;
    }
    return 0;
}

// Choose the priced, in-stock product with the smallest margin.
static Product *choose_gift(void) {
    Product *best = NULL;
    int best_margin = 0;

    for (Product *p = products; p != NULL; p = p->next) {
        if (p->price == -1 || p->head == NULL)
            continue;

        int margin = p->price - p->head->cost;

        if (best == NULL || margin < best_margin ||
            (margin == best_margin && strcmp(p->id, best->id) < 0)) {
            best = p;
            best_margin = margin;
        }
    }
    return best;
}

// Give one gift at a time, using FIFO and recalculating the choice.
static int give_gifts(int total) {
    int gift_count = total / 1000;
    int given = 0;
    int cost = 0;

    while (given < gift_count) {
        Product *p = choose_gift();
        if (p == NULL)
            break;

        int unit_cost = take_fifo(p, 1);
        printf("GIFT %s @%d\n", p->id, unit_cost);
        cost += unit_cost;
        given++;
    }

    if (given == 0)
        printf("GIFT none\n");
    if (given < gift_count)
        printf("GIFT_SHORT %d\n", gift_count - given);

    return cost;
}

// CHECKOUT: validate all items before any stock or totals change.
void checkout(const char *cid) {
    Cart *c = find_cart(cid);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    // An existing cart is closed on success or failure.
    c->active = 0;

    for (int i = 0; i < c->count; i++) {
        Product *p = c->items[i].product;
        int qty = c->items[i].qty;

        if (p->price == -1) {
            printf("ERR NO_PRICE\n");
            return;
        }
        if (!has_stock(p, qty)) {
            printf("ERR INSUFFICIENT %s\n", p->id);
            return;
        }
    }

    int total = 0, cost = 0;
    int applies = promotion_applies(c);
    printf("RECEIPT %s\n", cid);

    for (int i = 0; i < c->count; i++) {
        Product *p = c->items[i].product;
        int qty = c->items[i].qty;
        int percent = 100;
        if (applies && strcmp(p->id, promo.B) == 0)
            percent = promo.P;

        int subtotal = (p->price * qty * percent + 50) / 100;
        total += subtotal;

        if (percent != 100)
            printf("  %s x%d @%d *%d%% = %d\n",
                   p->id, qty, p->price, percent, subtotal);
        else
            printf("  %s x%d @%d = %d\n",
                   p->id, qty, p->price, subtotal);
    }

    for (int i = 0; i < c->count; i++)
        cost += take_fifo(c->items[i].product, c->items[i].qty);

    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);
    int transaction_gift_cost = give_gifts(total);
    printf("PROFIT %d\n", total - cost - transaction_gift_cost);

    revenue += total;
    cogs += cost;
    gift_cost += transaction_gift_cost;
}

// SAVE: write the five sections in Appendix A order.
void save_store(const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    int product_count = 0, batch_count = 0;
    for (Product *p = products; p != NULL; p = p->next) {
        product_count++;
        for (Batch *b = p->head; b != NULL; b = b->next)
            batch_count++;
    }

    fprintf(fp, "NEXT_BATCH %d\n", next_batch_id);
    fprintf(fp, "PRODUCTS %d\n", product_count);
    for (Product *p = products; p != NULL; p = p->next) {
        fprintf(fp, "%s %d\n", p->id, p->price);
        fprintf(fp, "%s\n", p->name);
    }

    fprintf(fp, "PROMO %d\n", promo.active);
    if (promo.active)
        fprintf(fp, "%s %d %s %d\n", promo.A, promo.N, promo.B, promo.P);

    fprintf(fp, "TOTALS %d %d %d\n", revenue, cogs, gift_cost);
    fprintf(fp, "BATCHES %d\n", batch_count);
    for (Product *p = products; p != NULL; p = p->next) {
        for (Batch *b = p->head; b != NULL; b = b->next)
            fprintf(fp, "%s %d %d %d\n", p->id, b->id, b->qty, b->cost);
    }

    fclose(fp);
    printf("OK SAVE\n");
}

// LOAD: the assignment guarantees a complete and valid save file.
void load_store(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    char line[256], pid[16];
    int product_count, batch_count, loaded_next;

    // Verify the first line is readable before discarding the current store.
    if (fgets(line, sizeof line, fp) == NULL ||
        sscanf(line, "NEXT_BATCH %d", &loaded_next) != 1) {
        fclose(fp);
        printf("ERR FILE_OPEN\n");
        return;
    }

    // Remaining records are guaranteed valid by the assignment.
    free_store();
    promo = (Promotion){0};
    next_batch_id = loaded_next;

    fgets(line, sizeof line, fp);
    sscanf(line, "PRODUCTS %d", &product_count);
    for (int i = 0; i < product_count; i++) {
        int price;
        fgets(line, sizeof line, fp);
        sscanf(line, "%15s %d", pid, &price);

        // A product name occupies an entire line; preserve all spaces.
        fgets(line, sizeof line, fp);
        line[strcspn(line, "\r\n")] = '\0';
        Product *p = create_product(pid, line);
        p->price = price;
    }

    fgets(line, sizeof line, fp);
    sscanf(line, "PROMO %d", &promo.active);
    if (promo.active) {
        fgets(line, sizeof line, fp);
        sscanf(line, "%15s %d %15s %d", promo.A, &promo.N, promo.B, &promo.P);
    }

    fgets(line, sizeof line, fp);
    sscanf(line, "TOTALS %d %d %d", &revenue, &cogs, &gift_cost);

    fgets(line, sizeof line, fp);
    sscanf(line, "BATCHES %d", &batch_count);
    for (int i = 0; i < batch_count; i++) {
        int id, qty, cost;
        fgets(line, sizeof line, fp);
        sscanf(line, "%15s %d %d %d", pid, &id, &qty, &cost);
        Product *p = find_product(pid);
        append_batch(p, id, qty, cost);
    }

    fclose(fp);
    printf("OK LOAD\n");
}

// QUIT: free batches before freeing their product.
void free_store(void) {
    memset(carts, 0, sizeof carts);
    while (products != NULL) {
        Product *p = products;
        products = p->next;
        while (p->head != NULL) {
            Batch *b = p->head;
            p->head = b->next;
            free(b);
        }
        free(p);
    }
}
