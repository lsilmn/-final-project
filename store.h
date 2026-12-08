#ifndef STORE_H
#define STORE_H

typedef struct Batch {
    int id;
    int qty;
    int cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char id[16];
    char name[32];
    int price;
    Batch *head;
    Batch *tail;
    struct Product *next;
} Product;

#define MAX_CARTS 10
#define MAX_ITEMS 100

typedef struct CartItem {
    Product *product;
    int qty;
} CartItem;

typedef struct Cart {
    char id[16];
    int active;
    int count;
    CartItem items[MAX_ITEMS];
} Cart;

typedef struct Promotion {
    int active;
    char A[16];
    int N;
    char B[16];
    int P;
} Promotion;

void create_cart(const char *cid);
void add_to_cart(const char *cid, const char *pid, int qty);
void checkout(const char *cid);
void set_promo(const char *A, int N, const char *B, int P);

void import_stock(const char *filename);
void set_price(const char *pid, int price);
void query_product(const char *pid);
void report(void);
void save_store(const char *filename);
void load_store(const char *filename);
void free_store(void);

#endif
