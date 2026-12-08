# Final Project Report: Store Inventory and Multi-Batch Pricing System

## 0. Basic Information

| Item | Content |
| --- | --- |
| Name | 林書民 |
| Student ID | 115550153 |
| GitHub repo URL | 待填入實際網址 |
| Development environment | Windows, Visual Studio Code, GCC 16.1.0 (MSYS2, Rev5) |
| Did you use AI? | Yes |

## 1. Program Structure

| File | Job | Main functions / contents |
| --- | --- | --- |
| `main.c` | 讀取指令、解析參數及呼叫對應函式。 | `main()` |
| `store.c` | 管理庫存、購物車、促銷、結帳、贈品、檔案及記憶體。 | `import_stock()`, `set_price()`, `query_product()`, `report()`, `create_cart()`, `add_to_cart()`, `checkout()`, `has_stock()`, `take_fifo()`, `set_promo()`, `promotion_applies()`, `choose_gift()`, `give_gifts()`, `save_store()`, `load_store()`, `free_store()` |
| `store.h` | 定義資料結構、常數及函式宣告。 | `Batch`, `Product`, `CartItem`, `Cart`, `Promotion` |

以 `PRICE P001 300` 為例，`main.c: main()` 透過 `fgets()` 讀取整行指令，使用 `sscanf()` 解析參數，並用 `strcmp()` 判斷指令種類，最後呼叫 `store.c: set_price()` 查找商品、修改售價並輸出結果。

## 2. Data Structures

```c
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
```

`Batch` 儲存批次編號、數量與單位成本。`Product` 儲存商品 ID、名稱及售價，`price = -1` 表示尚未定價；`head`、`tail` 分別指向最早及最後的批次。兩種結構的 `next` 指向同類型的下一個節點。

購物車使用固定大小的陣列，`active` 表示是否開啟，`count` 是不同商品的種類數，`CartItem.product` 指向原本的 Product 節點，讓各購物車共用庫存與售價。`Promotion` 中 `active` 表示是否存在促銷，A、B 為條件與折扣商品 ID，N 為門檻數量，P 為折扣後價格的百分比。贈品直接使用既有商品，不另外建立結構。`next_batch_id`、`revenue`、`cogs`、`gift_cost` 為全域統計資料。

**Data Structure Diagram**

```text
products
   |
   v
Product A ---------> Product B -------> NULL
    |                    |
    | head               | head
    v                    v
 Batch #1             Batch #3 (tail)
    |                    |
    v                   NULL
 Batch #2 (tail)
    |
   NULL

carts[MAX_CARTS]
    +-- Cart C1
    |     items[0] -----> Product A
    |     items[1] -----> Product B
    +-- Cart C2
          items[0] -----> Product A
```

**How do you keep the batches of a product in FIFO order?**

`store.c: append_batch()` 將新批次接到尾端，更新 `tail`；`take_fifo()` 從 `head` 扣除庫存，維持先進先出的順序。

**When is a batch freed, and how do you free all memory at QUIT?**

`store.c: take_fifo()` 在批次數量歸零時先更新 `head`，若沒有剩餘批次則將 `tail` 設為 NULL，再釋放舊節點。`free_store()` 先清空購物車陣列，再逐一釋放每個商品的所有 Batch，最後釋放 Product。購物車及促銷資料不是動態配置，因此不需 `free()`。

## 3. Key Logic

### 3.1 IMPORT

`store.c: import_stock()` 使用 `fgets()` 逐行讀取檔案，透過 `strstr()` 找出 `###`、`@@@`、`&&&` 並將分隔符號的第一個字元改為 `\0`，藉此分離 ID、商品名稱、數量與成本，不會移除名稱中的空白。

`find_product()` 查找商品，不存在時以 `create_product()` 依 ID 順序建立商品節點。不論商品是否已存在，都使用 `add_batch()` 透過 `next_batch_id++` 分配新編號，再呼叫 `append_batch()` 新增獨立批次。

### 3.2 CHECKOUT

`store.c: add_to_cart()` 依商品 ID 排序插入購物車項目，重複商品累加數量，且不預扣庫存。

`checkout()` 先將購物車標記為關閉，再依 ID 順序檢查所有商品的售價及庫存。`has_stock()` 逐批檢查，確認數量足夠便提早結束；若任一商品不符合條件，立即 return，不改變庫存及累積金額。

所有檢查通過後，使用 `promotion_applies()` 判斷商品 A 的數量是否達到門檻。只有條件成立時的商品 B 使用促銷百分比，其餘使用 100。`checkout()` 以 `(p->price * qty * percent + 50) / 100` 計算整項商品小計，藉由整數除法四捨五入。

`take_fifo()` 每次從最舊批次取出需求量與剩餘庫存中的較小值，累加成本，批次用完即釋放，直到全部需求完成。

`give_gifts()` 根據 `total / 1000` 計算贈品數量。每次透過 `choose_gift()` 排除無售價及無庫存商品，選擇 `p->price - p->head->cost` 最小的商品，相同時以 `strcmp()` 選 ID 較小者。接著使用 `take_fifo(p, 1)` 扣除贈品，累加成本並重新選擇。贈品不足時輸出 `GIFT_SHORT`，結帳仍成功。

最後以 TOTAL 減去商品成本與本次贈品成本計算 PROFIT，並分別更新 `revenue`、`cogs`、`gift_cost`。

### 3.3 SAVE and LOAD

`store.c: save_store()` 先計算商品及批次節點數，再以 `fprintf()` 依序儲存 NEXT_BATCH、PRODUCTS、PROMO、TOTALS、BATCHES。商品及批次的 Linked List 已依 ID 與 FIFO 順序排列，可直接走訪輸出。售完的商品仍儲存，購物車、指標與可計算的利潤不儲存。

`load_store()` 開啟檔案並確認第一行可讀取且能解析 NEXT_BATCH 後，才使用 `free_store()` 清除原本資料與購物車。其餘記錄依題目保證為合法格式。商品使用 `create_product()` 重新建立，名稱透過 `fgets()` 讀取整行，再以 `line[strcspn(line, "\r\n")] = '\0';` 移除換行符號而保留所有空白。

`append_batch()` 使用檔案內原有的批次 ID、數量及成本重建批次，且不增加 `next_batch_id`。NEXT_BATCH 直接取自存檔，因此即使最大的舊批次已售完，之後進貨也不會重複編號。

### 3.4 Error Handling

| Error | File / Function | Handling |
| --- | --- | --- |
| `ERR NO_PRODUCT` | `store.c: set_price(), query_product(), add_to_cart()` | 找不到商品時停止。 |
| `ERR NO_CART` | `store.c: add_to_cart(), checkout()` | 找不到開啟中的購物車時停止。 |
| `ERR NO_PRICE` | `store.c: checkout()` | 售價為 -1 時停止結帳。 |
| `ERR INSUFFICIENT` | `store.c: checkout()` | 庫存不足時停止結帳並輸出商品 ID。 |
| `ERR FILE_OPEN` | `store.c: import_stock(), save_store(), load_store()` | 無法開啟檔案時保留原有資料；IMPORT 與 LOAD 另檢查第一行是否可讀。 |

`add_to_cart()` 先呼叫 `find_cart()` 再呼叫 `find_product()`，兩者皆不存在時優先輸出 `ERR NO_CART`。`checkout()` 依商品 ID 順序先檢查售價再檢查庫存，遇到第一個錯誤便停止，且無論成功或失敗都會關閉該購物車。

`load_store()` 將開啟與讀取第一行的檢查放在 `free_store()` 之前，避免無法開啟或讀取的路徑清除原有商品、購物車、促銷及累積金額。

## 4. Testing

確認 P01 至 P10 全部通過。

PASS P01
PASS P02
PASS P03
PASS P04
PASS P05
PASS P06
PASS P07
PASS P08
PASS P09
PASS P10

Result: 10 of 10 tests passed.

Known issues: none.

## 5. Problems and Fixes


### Problem 1: double link list的實作

- **Problem:** 在設計商品與進貨批次的雙層 Linked List 時，對於兩層結構之間的指標關係不夠熟悉，尤其是在新增商品及進貨批次時，容易混淆不同指標的用途
- **Cause:**  Product 與 Batch 分別具有自己的 next 指標，而 Product 還需要透過 head 和 tail 管理其進貨批次，因此必須同時維護兩層 Linked List 的連接關係，當時搞不懂導致前面的實作速度很慢
- **Fix:** 將商品建立與批次新增拆分成 store.c 中的 create_product() 和 append_batch()，分別處理兩層 Linked List，並釐清各指標的用途，使資料結構更容易管理。

### Problem 2: FIFO的使用

- **Problem:** 在實作 FIFO 庫存扣除時，不太理解用完後應如何移除節點，以及更新head和tail指標的時機。
- **Cause:** 導致指向了不存在的記憶體史記憶體洩漏。
- **Fix:** 在take_fifo() 中，先將 head 指向下一個批次，再使用 free原本的節點。若 head 變成 NULL，則同步將 tail 設為 NULL

### Problem 3: Inefficient stock validation

- **Problem:** 在整合結帳功能與促銷功能時，多次遇到錯誤。在加入新邏輯時，常常導致前面寫好的也出錯。
- **Cause:** 花費多餘時間去除錯之前已經完成的程式碼
- **Fix:** 重新整理checkout()，並將促銷條件判斷獨立成promotion_applies()，使折扣判斷、金額計算及庫存分開處理。



## 6. AI Usage

| Item | Content |
| --- | --- |
| AI tools used | ChatGPT |
| Overall amount | AI 協助理解題目要求、規劃開發順序、設計資料結構、撰寫部分程式碼。 |

| # | What you used it for | What you adopted, changed or rejected | How you verified it |

| 1 | 題目理解與開發規劃 | 依 README 的建議分六階段開發 
| 2 | 處理庫存及 Linked List | 使用 Product、Batch 的雙層串列。 | P02 通過。 |
| 3 | 處理購物車與結帳 | 使用固定陣列、Product 指標及 FIFO。 | P03、P04、P10 通過。 |
| 4 | 處理促銷問題 | 採用 Promotion 結構與整數四捨五入。 | P05 通過。 |
| 5 | 處理贈品 | 採用 `choose_gift()`、`give_gifts()` 及 `take_fifo()`。 | P06 通過。 |
| 6 | SAVE、LOAD | 拆分 `add_batch()`、`append_batch()` 以保留批次編號及順序。 | P01、P07、P08 通過。 |
| 7 | 檢查程式碼是否有錯誤 | 依規定先檢查再修改資料。 | 通過10組公開測資 |
| 8 | 最終審查及額外測試 | 新增 `has_stock()` 及檔案第一行讀取檢查。 | AI 執行 90 組額外測試及 sanitizer 檢查 |
