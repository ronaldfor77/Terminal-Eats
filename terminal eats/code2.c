/*
 * Single-file Console Online Food Delivery System
 * Name: TERMINAL EATS
 * Universal ASCII UI | Auto-create data folder/files | Auto-save text DB
 * Roles: Admin, Customer, Restaurant, Rider
 * Features: Help System, Coupons, Ratings, Real-time Open/Close, Advanced Validation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <locale.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#define CREATE_DIR(path) _mkdir(path)
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
static void enable_vt_mode(void)
{
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE)
        return;
    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode))
        return;
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, mode);
    SetConsoleOutputCP(CP_UTF8);
}
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#define CREATE_DIR(path) mkdir(path, 0777)
static void enable_vt_mode(void) { (void)0; }
#endif

/* ========================================================================= *
 * CONFIGURATION & CONSTANTS                                                 *
 * ========================================================================= */

#define DATA_DIR "data"
#define REST_DIR "data/restaurants"
#define RIDER_DIR "data/riders"

#define USERS_FILE "data/users.txt"
#define PRODUCTS_FILE "data/products.txt"
#define ORDERS_FILE "data/orders.txt"
#define CART_FILE "data/cart.txt"
#define REVIEWS_FILE "data/reviews.txt"
#define COUPONS_FILE "data/coupons.txt"
#define SETTINGS_FILE "data/settings.txt"
#define LOGS_FILE "data/logs.txt"
#define HELP_FILE "data/help.txt"

#define REST_LIST_FILE "data/restaurants/restaurant_list.txt"
#define RIDERS_LIST_FILE "data/riders/riders.txt"

#define MAX_LINE 2048
#define MAX_NAME 80
#define MAX_EMAIL 100
#define MAX_PHONE 32
#define MAX_PASS 64
#define MAX_ADDR 160
#define MAX_CAT 64
#define MAX_PAY 32
#define MAX_CODE 32
#define MAX_COMMENT 256

#define CLR_RESET "\x1b[0m"
#define CLR_BOLD "\x1b[1m"
#define CLR_DIM "\x1b[2m"
#define CLR_RED "\x1b[31m"
#define CLR_GREEN "\x1b[32m"
#define CLR_YELLOW "\x1b[33m"
#define CLR_BLUE "\x1b[34m"
#define CLR_MAGENTA "\x1b[35m"
#define CLR_CYAN "\x1b[36m"

enum { ROLE_ADMIN = 1, ROLE_CUSTOMER = 2, ROLE_RESTAURANT = 3, ROLE_RIDER = 4 };
enum { ST_PENDING = 0, ST_CONFIRMED, ST_PREPARING, ST_READY, ST_OUT, ST_DELIVERED, ST_CANCELLED };

/* ========================================================================= *
 * DATA STRUCTURES & GLOBALS                                                 *
 * ========================================================================= */

typedef struct {
    int id;
    int role;
    int active;
    int online; 
    float balance;
    char name[MAX_NAME];
    char email[MAX_EMAIL];
    char password[MAX_PASS];
    char phone[MAX_PHONE];
    char address[MAX_ADDR];
} User;

typedef struct {
    int id;
    int restaurant_id;
    int active;
    int stock;
    int prep_time;
    int rating_count;
    float price;
    float rating_sum;
    char name[MAX_NAME];
    char category[MAX_CAT];
} Product;

typedef struct {
    int customer_id;
    int product_id;
    int quantity;
    float subtotal;
} CartItem;

typedef struct {
    int product_id;
    int quantity;
    float unit_price;
    float subtotal;
} OrderItem;

typedef struct {
    int id;
    int customer_id;
    int restaurant_id;
    int rider_id;
    int status;
    int item_count;
    float subtotal;
    float tax;
    float delivery_fee;
    float discount;
    float final_amount;
    char date[64];
    char address[MAX_ADDR];
    char payment[MAX_PAY];
    OrderItem *items;
} Order;

typedef struct {
    int id;
    int product_id;
    int customer_id;
    int rating;
    char comment[MAX_COMMENT];
    char date[64];
} Review;

typedef struct {
    char code[MAX_CODE];
    float discount_percent;
    int active;
    char description[128];
} Coupon;

typedef struct {
    int id;
    int user_id;
    int role;
    char identifier[MAX_EMAIL];
    char title[64];
    char description[256];
    char date[64];
    int status; 
} HelpReq;

typedef struct {
    float tax_rate;
    float delivery_fee;
    float platform_commission;
} Settings;

static User *users = NULL;
static int userCount = 0, userCap = 0;
static Product *products = NULL;
static int productCount = 0, productCap = 0;
static Order *orders = NULL;
static int orderCount = 0, orderCap = 0;
static Review *reviews = NULL;
static int reviewCount = 0, reviewCap = 0;
static Coupon *coupons = NULL;
static int couponCount = 0, couponCap = 0;
static CartItem *cart = NULL;
static int cartCount = 0, cartCap = 0;
static HelpReq *helps = NULL;
static int helpCount = 0, helpCap = 0;

static Settings settings = {0.05f, 20.0f, 0.12f};
static int sessionUserId = 0;

static const char *orderStatusText[] = {
    "Pending", "Confirmed", "Preparing", "Ready", "Out for Delivery", "Delivered", "Cancelled"};

/* ========================================================================= *
 * ALL FUNCTIONS LIST (MAP)                                                  *
 * ========================================================================= */

/* Utility helpers */
static void trim_newline(char *s);
static void safe_copy(char *dst, size_t dstsz, const char *src);
static void sanitize_pipe(char *str);
static void clear_screen(void);
static void sleep_ms(int ms);
static void read_line(const char *prompt, char *buf, size_t size);
static int read_int(const char *prompt);
static float read_float(const char *prompt);
static int is_blank(const char *s);
static void lower_str(char *s);
static int contains_case_insensitive(const char *haystack, const char *needle);
static void wait_enter(void);
static void banner(const char *title);
static void ok_msg(const char *msg);
static void err_msg(const char *msg);
static void warn_msg(const char *msg);
static void loading(const char *msg);
static int validate_email(const char *email);
static int validate_phone(const char *phone);
static int validate_password(const char *pw);
static int ensure_dir_and_files(void);
static void append_log(const char *msg);
static int split_fields(char *line, char **fields, int maxFields);
static void *xrealloc(void *ptr, size_t size);
static void ensure_user_cap(void);
static void ensure_product_cap(void);
static void ensure_order_cap(void);
static void ensure_review_cap(void);
static void ensure_coupon_cap(void);
static void ensure_cart_cap(void);
static void ensure_help_cap(void);

/* Find helpers */
static User *find_user_by_id(int id);
static User *find_user_by_id_any(int id);
static User *find_user_by_email_any(const char *email);
static Product *find_product_by_id(int id);
static Product *find_product_by_id_any(int id);
static Order *find_order_by_id(int id);
static Coupon *find_coupon(const char *code);
static HelpReq *find_help_by_id(int id);
static User *current_user(void);
static int next_user_id(void);
static int next_product_id(void);
static int next_order_id(void);
static int next_review_id(void);
static int next_help_id(void);

/* Save / load */
static void free_orders_items(void);
static void save_users(void);
static void save_products(void);
static void save_coupons(void);
static void save_reviews(void);
static void save_settings(void);
static void save_cart(void);
static void save_orders(void);
static void save_help(void);
static void save_all(void);
static void load_users(void);
static void load_products(void);
static void load_coupons(void);
static void load_reviews(void);
static void load_settings(void);
static void load_cart(void);
static void load_orders(void);
static void load_help(void);

/* Initial Seed Data */
static void add_demo_user(int role, const char* name, const char* email, const char* pass, const char* phone, const char* addr, int online);
static void add_demo_product(int rest_id, const char* name, const char* cat, float price, int stock, int rating_val);
static void seed_defaults_if_needed(void);
static void load_all(void);

/* Status / display helpers */
static const char *role_name(int role);
static const char *status_name(int st);
static void print_order_timeline(int status);
static float product_avg_rating(const Product *p);
static void get_rating_string(const Product *p, char *buf, size_t sz);

/* Cart helpers */
static int cart_index_for_customer_product(int customerId, int productId);
static int cart_count_for_customer(int customerId);
static void cart_remove_customer_index(int customerId, int productId);
static void cart_clear_customer(int customerId);
static int cart_restriction_ok(int customerId, int restaurantId);

/* Order / Review helpers */
static void credit_on_delivery(Order *o);
static void restore_stock_for_order(const Order *o);
static void deduct_stock_for_items(const OrderItem *items, int itemCount);
static int has_delivered_product(int customer_id, int product_id);
static int already_rated(int customer_id, int product_id);

/* Auth & Help */
static void submit_help_request(void);
static void register_user(int role);
static int login_user(int expected_role);
static void logout_user(void);

/* UI Panels */
static void show_products_table(int restaurant_id, const char *filterKeyword);
static void add_item_to_cart_logic(int customerId, int pid);
static void customer_browse_restaurants(int customerId);
static void customer_search_food(void);
static void customer_view_coupons(void);
static void customer_view_cart(int customerId);
static void customer_checkout(void);
static void customer_track_orders(void);
static void customer_review_food(void);
static void customer_update_profile(void);
static void customer_menu(void);

static void restaurant_add_product(User *me);
static void restaurant_edit_product(User *me);
static void restaurant_delete_product(User *me);
static void restaurant_view_orders(User *me);
static void restaurant_menu(void);

static void rider_view_available(void);
static void rider_active_delivery(void);
static void rider_menu(void);

static void admin_stats(void);
static void admin_manage_users(void);
static void admin_manage_coupons(void);
static void admin_manage_settings(void);
static void admin_manage_orders(void);
static void admin_view_restaurants(void);
static void admin_view_help_requests(void);
static void admin_menu(void);

static void show_contribution(void);
static void free_all_resources(void);

/* ========================================================================= *
 * MAIN ENTRY POINT                                                          *
 * ========================================================================= */

int main(void) {
    setlocale(LC_ALL, "");
    enable_vt_mode();
    ensure_dir_and_files();
    load_all();

    while (1) {
        banner("Select Your Role");
        printf(CLR_BOLD "Welcome to the vibrant TERMINAL EATS system!\n\n" CLR_RESET);
        printf(" 1. Customer\n");
        printf(" 2. Restaurant Owner\n");
        printf(" 3. Delivery Rider\n");
        printf(" 4. System Admin\n");
        printf(" 5. Help & Support\n");
        printf(" 6. Contribution\n");
        printf(" 0. Exit System\n");
        int ch = read_int("Choice: ");

        if (ch >= 1 && ch <= 4) {
            int selected_role = 0;
            if (ch == 1) selected_role = ROLE_CUSTOMER;
            else if (ch == 2) selected_role = ROLE_RESTAURANT;
            else if (ch == 3) selected_role = ROLE_RIDER;
            else if (ch == 4) selected_role = ROLE_ADMIN;

            while (1) {
                char title[64];
                snprintf(title, sizeof(title), "%s Portal", role_name(selected_role));
                banner(title);
                printf(" 1. Login\n");
                printf(" 2. Register\n");
                printf(" 0. Back\n");
                int auth_ch = read_int("Choice: ");

                if (auth_ch == 1) {
                    if (login_user(selected_role)) {
                        if (selected_role == ROLE_ADMIN) admin_menu();
                        else if (selected_role == ROLE_CUSTOMER) customer_menu();
                        else if (selected_role == ROLE_RESTAURANT) restaurant_menu();
                        else if (selected_role == ROLE_RIDER) rider_menu();
                        break;
                    }
                } else if (auth_ch == 2) {
                    register_user(selected_role);
                } else if (auth_ch == 0) {
                    break;
                } else {
                    err_msg("Invalid choice.");
                    wait_enter();
                }
            }
        } else if (ch == 5) {
            submit_help_request();
        } else if (ch == 6) {
            show_contribution();
        } else if (ch == 0) {
            banner("Saving & Exiting");
            save_all();
            append_log("System exited");
            loading("Saving data");
            printf(CLR_GREEN "Goodbye! Your data was saved safely.\n" CLR_RESET);
            break;
        } else {
            err_msg("Invalid choice.");
            wait_enter();
        }
    }

    free_all_resources();
    return 0;
}

/* ========================================================================= *
 * FUNCTION DEFINITIONS                                                      *
 * ========================================================================= */

/* ------------------------- Utility helpers ------------------------- */

static void trim_newline(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

static void safe_copy(char *dst, size_t dstsz, const char *src) {
    if (!dst || dstsz == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    snprintf(dst, dstsz, "%s", src);
}

static void sanitize_pipe(char *str) {
    for (char *p = str; *p; p++) if (*p == '|') *p = '-';
}

static void clear_screen(void) {
    printf("\x1b[2J\x1b[H");
    fflush(stdout);
}

static void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    clock_t start = clock();
    clock_t wait = (clock_t)((double)ms * (double)CLOCKS_PER_SEC / 1000.0);
    while ((clock() - start) < wait) { }
#endif
}

static void read_line(const char *prompt, char *buf, size_t size) {
    if (prompt) printf("%s", prompt);
    if (!fgets(buf, (int)size, stdin)) {
        buf[0] = '\0';
        return;
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        trim_newline(buf);
    } else if (len == size - 1) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }
}

static int read_int(const char *prompt) {
    char buf[64];
    read_line(prompt, buf, sizeof(buf));
    return (int)strtol(buf, NULL, 10);
}

static float read_float(const char *prompt) {
    char buf[64];
    read_line(prompt, buf, sizeof(buf));
    return (float)strtof(buf, NULL);
}

static int is_blank(const char *s) {
    if (!s) return 1;
    while (*s) {
        if (!isspace((unsigned char)*s)) return 0;
        s++;
    }
    return 1;
}

static void lower_str(char *s) {
    for (; s && *s; ++s) *s = (char)tolower((unsigned char)*s);
}

static int contains_case_insensitive(const char *haystack, const char *needle) {
    if (!haystack || !needle) return 0;
    char a[MAX_LINE], b[MAX_LINE];
    snprintf(a, sizeof(a), "%s", haystack);
    snprintf(b, sizeof(b), "%s", needle);
    lower_str(a); lower_str(b);
    return strstr(a, b) != NULL;
}

static void wait_enter(void) {
    printf(CLR_CYAN "\nPress ENTER to continue..." CLR_RESET);
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

static void banner(const char *title) {
    clear_screen();
    printf(CLR_MAGENTA "+------------------------------------------------------------------------------+\n" CLR_RESET);
    printf(CLR_MAGENTA "|" CLR_BOLD CLR_YELLOW "                 TERMINAL EATS - ONLINE FOOD DELIVERY SYSTEM                  " CLR_RESET CLR_MAGENTA "|\n" CLR_RESET);
    printf(CLR_MAGENTA "+------------------------------------------------------------------------------+\n" CLR_RESET);
    printf(CLR_MAGENTA "|" CLR_BOLD CLR_CYAN " %-76s " CLR_RESET CLR_MAGENTA "|\n" CLR_RESET, title);
    printf(CLR_MAGENTA "+------------------------------------------------------------------------------+\n\n" CLR_RESET);
}

static void ok_msg(const char *msg) { printf(CLR_GREEN "[+] %s\n" CLR_RESET, msg); }
static void err_msg(const char *msg) { printf(CLR_RED "[-] %s\n" CLR_RESET, msg); }
static void warn_msg(const char *msg) { printf(CLR_YELLOW "[!] %s\n" CLR_RESET, msg); }

static void loading(const char *msg) {
    const char anim[] = "|/-\\";
    printf(CLR_CYAN "%s " CLR_RESET, msg);
    for (int i = 0; i < 16; i++) {
        printf(CLR_YELLOW "%c\b" CLR_RESET, anim[i % 4]);
        fflush(stdout);
        sleep_ms(70);
    }
    printf(CLR_GREEN "Done!\n" CLR_RESET);
}

static int validate_email(const char *email) {
    return email && strchr(email, '@') && strchr(email, '.');
}

static int validate_phone(const char *phone) {
    if (!phone || strlen(phone) < 6) return 0;
    for (const char *p = phone; *p; ++p) {
        if (!isdigit((unsigned char)*p) && *p != '+' && *p != '-' && *p != ' ') return 0;
    }
    return 1;
}

static int validate_password(const char *pw) {
    return pw && strlen(pw) >= 6;
}

static int ensure_dir_and_files(void) {
    CREATE_DIR(DATA_DIR);
    CREATE_DIR(REST_DIR);
    CREATE_DIR(RIDER_DIR);
    const char *files[] = {
        USERS_FILE, PRODUCTS_FILE, ORDERS_FILE, CART_FILE,
        REVIEWS_FILE, COUPONS_FILE, SETTINGS_FILE, LOGS_FILE, HELP_FILE,
        REST_LIST_FILE, RIDERS_LIST_FILE};
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        FILE *f = fopen(files[i], "a");
        if (f) fclose(f);
    }
    return 1;
}

static void append_log(const char *msg) {
    FILE *f = fopen(LOGS_FILE, "a");
    if (!f) return;
    time_t t = time(NULL);
    struct tm *tmv = localtime(&t);
    if (tmv) {
        fprintf(f, "[%04d-%02d-%02d %02d:%02d:%02d] %s\n",
                tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday,
                tmv->tm_hour, tmv->tm_min, tmv->tm_sec, msg);
    } else {
        fprintf(f, "[time] %s\n", msg);
    }
    fclose(f);
}

static int split_fields(char *line, char **fields, int maxFields) {
    int count = 0;
    char *p = line;
    fields[count++] = p;
    while (*p && count < maxFields) {
        if (*p == '|') {
            *p = '\0';
            fields[count++] = p + 1;
        }
        p++;
    }
    return count;
}

static void *xrealloc(void *ptr, size_t size) {
    void *p = realloc(ptr, size);
    if (!p && size != 0) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }
    return p;
}

static void ensure_user_cap(void) {
    if (userCount >= userCap) {
        userCap = userCap ? userCap * 2 : 8;
        users = (User *)xrealloc(users, (size_t)userCap * sizeof(User));
    }
}
static void ensure_product_cap(void) {
    if (productCount >= productCap) {
        productCap = productCap ? productCap * 2 : 8;
        products = (Product *)xrealloc(products, (size_t)productCap * sizeof(Product));
    }
}
static void ensure_order_cap(void) {
    if (orderCount >= orderCap) {
        orderCap = orderCap ? orderCap * 2 : 8;
        orders = (Order *)xrealloc(orders, (size_t)orderCap * sizeof(Order));
    }
}
static void ensure_review_cap(void) {
    if (reviewCount >= reviewCap) {
        reviewCap = reviewCap ? reviewCap * 2 : 8;
        reviews = (Review *)xrealloc(reviews, (size_t)reviewCap * sizeof(Review));
    }
}
static void ensure_coupon_cap(void) {
    if (couponCount >= couponCap) {
        couponCap = couponCap ? couponCap * 2 : 8;
        coupons = (Coupon *)xrealloc(coupons, (size_t)couponCap * sizeof(Coupon));
    }
}
static void ensure_cart_cap(void) {
    if (cartCount >= cartCap) {
        cartCap = cartCap ? cartCap * 2 : 8;
        cart = (CartItem *)xrealloc(cart, (size_t)cartCap * sizeof(CartItem));
    }
}
static void ensure_help_cap(void) {
    if (helpCount >= helpCap) {
        helpCap = helpCap ? helpCap * 2 : 8;
        helps = (HelpReq *)xrealloc(helps, (size_t)helpCap * sizeof(HelpReq));
    }
}

/* ------------------------- Find helpers ------------------------- */

static User *find_user_by_id(int id) {
    for (int i = 0; i < userCount; i++)
        if (users[i].id == id && users[i].active)
            return &users[i];
    return NULL;
}

static User *find_user_by_id_any(int id) {
    for (int i = 0; i < userCount; i++)
        if (users[i].id == id)
            return &users[i];
    return NULL;
}

static User *find_user_by_email_any(const char *email) {
    for (int i = 0; i < userCount; i++)
        if (strcmp(users[i].email, email) == 0)
            return &users[i];
    return NULL;
}
static Product *find_product_by_id(int id) {
    for (int i = 0; i < productCount; i++)
        if (products[i].id == id && products[i].active)
            return &products[i];
    return NULL;
}
static Product *find_product_by_id_any(int id) {
    for (int i = 0; i < productCount; i++)
        if (products[i].id == id)
            return &products[i];
    return NULL;
}
static Order *find_order_by_id(int id) {
    for (int i = 0; i < orderCount; i++)
        if (orders[i].id == id)
            return &orders[i];
    return NULL;
}
static Coupon *find_coupon(const char *code) {
    for (int i = 0; i < couponCount; i++)
        if (coupons[i].active && strcmp(coupons[i].code, code) == 0)
            return &coupons[i];
    return NULL;
}
static HelpReq *find_help_by_id(int id) {
    for (int i = 0; i < helpCount; i++)
        if (helps[i].id == id)
            return &helps[i];
    return NULL;
}
static User *current_user(void) {
    return sessionUserId ? find_user_by_id(sessionUserId) : NULL;
}

static int next_user_id(void) {
    int max = 0; for (int i = 0; i < userCount; i++) if (users[i].id > max) max = users[i].id; return max + 1;
}
static int next_product_id(void) {
    int max = 0; for (int i = 0; i < productCount; i++) if (products[i].id > max) max = products[i].id; return max + 1;
}
static int next_order_id(void) {
    int max = 0; for (int i = 0; i < orderCount; i++) if (orders[i].id > max) max = orders[i].id; return max + 1;
}
static int next_review_id(void) {
    int max = 0; for (int i = 0; i < reviewCount; i++) if (reviews[i].id > max) max = reviews[i].id; return max + 1;
}
static int next_help_id(void) {
    int max = 0; for (int i = 0; i < helpCount; i++) if (helps[i].id > max) max = helps[i].id; return max + 1;
}

/* ------------------------- Save / load ------------------------- */

static void free_orders_items(void) {
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].items) {
            free(orders[i].items);
            orders[i].items = NULL;
        }
        orders[i].item_count = 0;
    }
}

static void save_users(void) {
    FILE *f = fopen(USERS_FILE, "w"); 
    FILE *f_rest = fopen(REST_LIST_FILE, "w");
    FILE *f_rider = fopen(RIDERS_LIST_FILE, "w");

    for (int i = 0; i < userCount; i++) {
        if (f) {
            fprintf(f, "%d|%d|%d|%d|%.2f|%s|%s|%s|%s|%s\n",
                    users[i].id, users[i].role, users[i].active, users[i].online, users[i].balance,
                    users[i].name, users[i].email, users[i].password, users[i].phone, users[i].address);
        }
        
        // Export to structured sub-files
        if (users[i].role == ROLE_RESTAURANT && f_rest) {
            fprintf(f_rest, "%d|%s|%s|%d|%d\n", users[i].id, users[i].name, users[i].address, users[i].online, users[i].active);
        }
        if (users[i].role == ROLE_RIDER && f_rider) {
            fprintf(f_rider, "%d|%s|%s|%d|%d\n", users[i].id, users[i].name, users[i].phone, users[i].online, users[i].active);
        }
    }
    if (f) fclose(f);
    if (f_rest) fclose(f_rest);
    if (f_rider) fclose(f_rider);
}

static void save_products(void) {
    FILE *f = fopen(PRODUCTS_FILE, "w");
    if (f) {
        for (int i = 0; i < productCount; i++) {
            fprintf(f, "%d|%d|%d|%d|%d|%.2f|%.2f|%d|%s|%s\n",
                    products[i].id, products[i].restaurant_id, products[i].active, products[i].stock,
                    products[i].prep_time, products[i].price, products[i].rating_sum, products[i].rating_count,
                    products[i].name, products[i].category);
        }
        fclose(f);
    }
    
    // Create individual menu files for architecture compliance
    for (int u = 0; u < userCount; u++) {
        if (users[u].role == ROLE_RESTAURANT) {
            char path[256];
            snprintf(path, sizeof(path), "%s/menu_%d.txt", REST_DIR, users[u].id);
            FILE *fm = fopen(path, "w");
            if (fm) {
                for (int p = 0; p < productCount; p++) {
                    if (products[p].restaurant_id == users[u].id && products[p].active) {
                        fprintf(fm, "%d|%s|%s|%.2f|%d\n", products[p].id, products[p].name, products[p].category, products[p].price, products[p].stock);
                    }
                }
                fclose(fm);
            }
        }
    }
}

static void save_coupons(void) {
    FILE *f = fopen(COUPONS_FILE, "w"); if (!f) return;
    for (int i = 0; i < couponCount; i++) {
        fprintf(f, "%s|%.2f|%d|%s\n", coupons[i].code, coupons[i].discount_percent, coupons[i].active, coupons[i].description);
    }
    fclose(f);
}

static void save_reviews(void) {
    FILE *f = fopen(REVIEWS_FILE, "w"); if (!f) return;
    for (int i = 0; i < reviewCount; i++) {
        fprintf(f, "%d|%d|%d|%d|%s|%s\n",
                reviews[i].id, reviews[i].product_id, reviews[i].customer_id, reviews[i].rating,
                reviews[i].comment, reviews[i].date);
    }
    fclose(f);
}

static void save_settings(void) {
    FILE *f = fopen(SETTINGS_FILE, "w"); if (!f) return;
    fprintf(f, "tax_rate|%.4f\n", settings.tax_rate);
    fprintf(f, "delivery_fee|%.2f\n", settings.delivery_fee);
    fprintf(f, "platform_commission|%.4f\n", settings.platform_commission);
    fclose(f);
}

static void save_cart(void) {
    FILE *f = fopen(CART_FILE, "w"); if (!f) return;
    for (int i = 0; i < cartCount; i++) {
        fprintf(f, "%d|%d|%d|%.2f\n", cart[i].customer_id, cart[i].product_id, cart[i].quantity, cart[i].subtotal);
    }
    fclose(f);
}

static void save_orders(void) {
    FILE *f = fopen(ORDERS_FILE, "w"); if (!f) return;
    for (int i = 0; i < orderCount; i++) {
        fprintf(f, "%d|%d|%d|%d|%d|%s|%.2f|%.2f|%.2f|%.2f|%.2f|%s|%s|%d|",
                orders[i].id, orders[i].customer_id, orders[i].restaurant_id, orders[i].rider_id,
                orders[i].status, orders[i].date, orders[i].subtotal, orders[i].tax,
                orders[i].delivery_fee, orders[i].discount, orders[i].final_amount,
                orders[i].address, orders[i].payment, orders[i].item_count);
        for (int j = 0; j < orders[i].item_count; j++) {
            fprintf(f, "%d,%d,%.2f,%.2f", orders[i].items[j].product_id, orders[i].items[j].quantity,
                    orders[i].items[j].unit_price, orders[i].items[j].subtotal);
            if (j + 1 < orders[i].item_count) fprintf(f, ";");
        }
        fprintf(f, "\n");
    }
    fclose(f);
}

static void save_help(void) {
    FILE *f = fopen(HELP_FILE, "w"); if (!f) return;
    for (int i = 0; i < helpCount; i++) {
        fprintf(f, "%d|%d|%d|%s|%s|%s|%s|%d\n",
                helps[i].id, helps[i].user_id, helps[i].role, helps[i].identifier,
                helps[i].title, helps[i].description, helps[i].date, helps[i].status);
    }
    fclose(f);
}

static void save_all(void) {
    save_users();
    save_products();
    save_orders();
    save_cart();
    save_reviews();
    save_coupons();
    save_settings();
    save_help();
}

static void load_users(void) {
    userCount = 0;
    FILE *f = fopen(USERS_FILE, "r"); if (!f) return;
    char line[MAX_LINE], *fields[10];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (is_blank(line)) continue;
        int n = split_fields(line, fields, 10);
        if (n < 10) continue;
        ensure_user_cap();
        User *u = &users[userCount++];
        u->id = atoi(fields[0]);
        u->role = atoi(fields[1]);
        u->active = atoi(fields[2]);
        u->online = atoi(fields[3]);
        u->balance = (float)atof(fields[4]);
        safe_copy(u->name, sizeof(u->name), fields[5]);
        safe_copy(u->email, sizeof(u->email), fields[6]);
        safe_copy(u->password, sizeof(u->password), fields[7]);
        safe_copy(u->phone, sizeof(u->phone), fields[8]);
        safe_copy(u->address, sizeof(u->address), fields[9]);
    }
    fclose(f);
}

static void load_products(void) {
    productCount = 0;
    FILE *f = fopen(PRODUCTS_FILE, "r"); if (!f) return;
    char line[MAX_LINE], *fields[10];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (is_blank(line)) continue;
        int n = split_fields(line, fields, 10);
        if (n < 10) continue;
        ensure_product_cap();
        Product *p = &products[productCount++];
        p->id = atoi(fields[0]);
        p->restaurant_id = atoi(fields[1]);
        p->active = atoi(fields[2]);
        p->stock = atoi(fields[3]);
        p->prep_time = atoi(fields[4]);
        p->price = (float)atof(fields[5]);
        p->rating_sum = (float)atof(fields[6]);
        p->rating_count = atoi(fields[7]);
        safe_copy(p->name, sizeof(p->name), fields[8]);
        safe_copy(p->category, sizeof(p->category), fields[9]);
    }
    fclose(f);
}

static void load_coupons(void) {
    couponCount = 0;
    FILE *f = fopen(COUPONS_FILE, "r"); if (!f) return;
    char line[MAX_LINE], *fields[4];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (is_blank(line)) continue;
        int n = split_fields(line, fields, 4);
        if (n < 3) continue;
        ensure_coupon_cap();
        Coupon *c = &coupons[couponCount++];
        safe_copy(c->code, sizeof(c->code), fields[0]);
        c->discount_percent = (float)atof(fields[1]);
        c->active = atoi(fields[2]);
        if (n >= 4) safe_copy(c->description, sizeof(c->description), fields[3]);
        else safe_copy(c->description, sizeof(c->description), "Special Discount");
    }
    fclose(f);
}

static void load_reviews(void) {
    reviewCount = 0;
    FILE *f = fopen(REVIEWS_FILE, "r"); if (!f) return;
    char line[MAX_LINE], *fields[6];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (is_blank(line)) continue;
        int n = split_fields(line, fields, 6);
        if (n < 6) continue;
        ensure_review_cap();
        Review *r = &reviews[reviewCount++];
        r->id = atoi(fields[0]);
        r->product_id = atoi(fields[1]);
        r->customer_id = atoi(fields[2]);
        r->rating = atoi(fields[3]);
        safe_copy(r->comment, sizeof(r->comment), fields[4]);
        safe_copy(r->date, sizeof(r->date), fields[5]);
    }
    fclose(f);
}

static void load_settings(void) {
    FILE *f = fopen(SETTINGS_FILE, "r"); if (!f) return;
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (is_blank(line)) continue;
        char *k = strtok(line, "|");
        char *v = strtok(NULL, "|");
        if (!k || !v) continue;
        if (strcmp(k, "tax_rate") == 0) settings.tax_rate = (float)atof(v);
        else if (strcmp(k, "delivery_fee") == 0) settings.delivery_fee = (float)atof(v);
        else if (strcmp(k, "platform_commission") == 0) settings.platform_commission = (float)atof(v);
    }
    fclose(f);
}

static void load_cart(void) {
    cartCount = 0;
    FILE *f = fopen(CART_FILE, "r"); if (!f) return;
    char line[MAX_LINE], *fields[4];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (is_blank(line)) continue;
        int n = split_fields(line, fields, 4);
        if (n < 4) continue;
        ensure_cart_cap();
        cart[cartCount].customer_id = atoi(fields[0]);
        cart[cartCount].product_id = atoi(fields[1]);
        cart[cartCount].quantity = atoi(fields[2]);
        cart[cartCount].subtotal = (float)atof(fields[3]);
        cartCount++;
    }
    fclose(f);
}

static void load_orders(void) {
    free_orders_items();
    orderCount = 0;
    FILE *f = fopen(ORDERS_FILE, "r"); if (!f) return;
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (is_blank(line)) continue;

        char *fields[15];
        int n = split_fields(line, fields, 15);
        if (n < 14) continue;

        ensure_order_cap();
        Order *o = &orders[orderCount++];
        memset(o, 0, sizeof(*o));
        o->id = atoi(fields[0]);
        o->customer_id = atoi(fields[1]);
        o->restaurant_id = atoi(fields[2]);
        o->rider_id = atoi(fields[3]);
        o->status = atoi(fields[4]);
        safe_copy(o->date, sizeof(o->date), fields[5]);
        o->subtotal = (float)atof(fields[6]);
        o->tax = (float)atof(fields[7]);
        o->delivery_fee = (float)atof(fields[8]);
        o->discount = (float)atof(fields[9]);
        o->final_amount = (float)atof(fields[10]);
        safe_copy(o->address, sizeof(o->address), fields[11]);
        safe_copy(o->payment, sizeof(o->payment), fields[12]);
        o->item_count = atoi(fields[13]);
        o->items = NULL;

        if (n >= 15 && o->item_count > 0) {
            o->items = (OrderItem *)calloc((size_t)o->item_count, sizeof(OrderItem));
            if (!o->items) exit(1);
            char itemsCopy[MAX_LINE];
            safe_copy(itemsCopy, sizeof(itemsCopy), fields[14]);
            int idx = 0;
            char *token = strtok(itemsCopy, ";");
            while (token && idx < o->item_count) {
                char *ip[4];
                char itemBuf[128];
                snprintf(itemBuf, sizeof(itemBuf), "%s", token);
                int m = 0;
                char *p = itemBuf;
                ip[m++] = p;
                while (*p && m < 4) {
                    if (*p == ',') { *p = '\0'; ip[m++] = p + 1; }
                    p++;
                }
                if (m >= 4) {
                    o->items[idx].product_id = atoi(ip[0]);
                    o->items[idx].quantity = atoi(ip[1]);
                    o->items[idx].unit_price = (float)atof(ip[2]);
                    o->items[idx].subtotal = (float)atof(ip[3]);
                }
                idx++;
                token = strtok(NULL, ";");
            }
        }
    }
    fclose(f);
}

static void load_help(void) {
    helpCount = 0;
    FILE *f = fopen(HELP_FILE, "r"); if (!f) return;
    char line[MAX_LINE], *fields[8];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (is_blank(line)) continue;
        int n = split_fields(line, fields, 8);
        if (n < 8) continue;
        ensure_help_cap();
        HelpReq *h = &helps[helpCount++];
        h->id = atoi(fields[0]);
        h->user_id = atoi(fields[1]);
        h->role = atoi(fields[2]);
        safe_copy(h->identifier, sizeof(h->identifier), fields[3]);
        safe_copy(h->title, sizeof(h->title), fields[4]);
        safe_copy(h->description, sizeof(h->description), fields[5]);
        safe_copy(h->date, sizeof(h->date), fields[6]);
        h->status = atoi(fields[7]);
    }
    fclose(f);
}

/* ------------------------- Initial Seed Data ------------------------- */

static void add_demo_user(int role, const char* name, const char* email, const char* pass, const char* phone, const char* addr, int online) {
    ensure_user_cap();
    User u;
    memset(&u, 0, sizeof(u));
    u.id = next_user_id();
    u.role = role;
    u.active = 1;
    u.online = online;
    u.balance = 0.0f;
    safe_copy(u.name, sizeof(u.name), name);
    safe_copy(u.email, sizeof(u.email), email);
    safe_copy(u.password, sizeof(u.password), pass);
    safe_copy(u.phone, sizeof(u.phone), phone);
    safe_copy(u.address, sizeof(u.address), addr);
    users[userCount++] = u;
}

static void add_demo_product(int rest_id, const char* name, const char* cat, float price, int stock, int rating_val) {
    ensure_product_cap();
    Product p;
    memset(&p, 0, sizeof(p));
    p.id = next_product_id();
    p.restaurant_id = rest_id;
    p.active = 1;
    p.stock = stock;
    p.prep_time = 15;
    p.price = price;
    p.rating_count = 10;
    // Fix: Proper rating calculation mechanism
    p.rating_sum = (float)(rating_val * 10);
    safe_copy(p.name, sizeof(p.name), name);
    safe_copy(p.category, sizeof(p.category), cat);
    products[productCount++] = p;
}

static void seed_defaults_if_needed(void) {
    if (userCount == 0) {
        /* 1 Admin */
        add_demo_user(ROLE_ADMIN, "System Admin", "admin@food.com", "admin123", "0000000000", "HQ", 0);
        
        /* 5 Customers */
        add_demo_user(ROLE_CUSTOMER, "John Doe", "john@food.com", "cust123", "3333333331", "Apt 101", 0);
        add_demo_user(ROLE_CUSTOMER, "Jane Smith", "jane@food.com", "cust123", "3333333332", "Apt 202", 0);
        add_demo_user(ROLE_CUSTOMER, "Alice Brown", "alice@food.com", "cust123", "3333333333", "Apt 303", 0);
        add_demo_user(ROLE_CUSTOMER, "Bob White", "bob@food.com", "cust123", "3333333334", "Apt 404", 0);
        add_demo_user(ROLE_CUSTOMER, "Charlie Green", "charlie@food.com", "cust123", "3333333335", "Apt 505", 0);
        
        /* 10 Restaurants (ALL ACTIVE & OPEN by default) */
        add_demo_user(ROLE_RESTAURANT, "Burger King", "burgerking@food.com", "rest123", "1111111111", "Central Mall", 1);
        add_demo_user(ROLE_RESTAURANT, "Pizza Hut", "pizzahut@food.com", "rest123", "1111111112", "Downtown Street", 1);
        add_demo_user(ROLE_RESTAURANT, "KFC", "kfc@food.com", "rest123", "1111111113", "Gulshan", 1);
        add_demo_user(ROLE_RESTAURANT, "BFC", "bfc@food.com", "rest123", "1111111114", "Banani", 1);
        add_demo_user(ROLE_RESTAURANT, "Bhai Bhai Restaurant", "bhaibhai@food.com", "rest123", "1111111115", "Mirpur 10", 1);
        add_demo_user(ROLE_RESTAURANT, "Mayer Dua Restaurant", "mayerdua@food.com", "rest123", "1111111116", "Savar", 1);
        add_demo_user(ROLE_RESTAURANT, "Jelian Restaurant", "jelian@food.com", "rest123", "1111111117", "Uttara", 1);
        add_demo_user(ROLE_RESTAURANT, "Taaza", "taaza@food.com", "rest123", "1111111118", "Dhanmondi", 1);
        add_demo_user(ROLE_RESTAURANT, "Food Village", "foodvillage@food.com", "rest123", "1111111119", "Mohakhali", 1);
        add_demo_user(ROLE_RESTAURANT, "Deshi Hotel", "deshi@food.com", "rest123", "1111111120", "Motijheel", 1);
        
        /* 8 Riders (ALL OFFLINE by default) */
        add_demo_user(ROLE_RIDER, "Rider 1", "rider1@rider.com", "rider123", "2222222221", "Base A", 0);
        add_demo_user(ROLE_RIDER, "Rider 2", "rider2@rider.com", "rider123", "2222222222", "Base B", 0);
        add_demo_user(ROLE_RIDER, "Rider 3", "rider3@rider.com", "rider123", "2222222223", "Base C", 0);
        add_demo_user(ROLE_RIDER, "Rider 4", "rider4@rider.com", "rider123", "2222222224", "Base D", 0);
        add_demo_user(ROLE_RIDER, "Rider 5", "rider5@rider.com", "rider123", "2222222225", "Base E", 0);
        add_demo_user(ROLE_RIDER, "Speedy Joe", "joe@rider.com", "rider123", "2222222226", "Base Alpha", 0);
        add_demo_user(ROLE_RIDER, "Night Rider", "night@rider.com", "rider123", "2222222227", "Base Beta", 0);
        add_demo_user(ROLE_RIDER, "Fast Flash", "flash@rider.com", "rider123", "2222222228", "Base Gamma", 0);
    }
    
    if (productCount == 0) {
        /* Restaurant 7: Burger King */
        add_demo_product(7, "Burger", "Fast Food", 150.0f, 50, 5);
        add_demo_product(7, "Chicken Burger", "Fast Food", 180.0f, 30, 4);
        add_demo_product(7, "Fries", "Fast Food", 80.0f, 100, 5);
        add_demo_product(7, "Nuggets", "Fast Food", 120.0f, 80, 4);
        add_demo_product(7, "Cold Cola", "Drinks", 50.0f, 200, 3);

        /* Restaurant 8: Pizza Hut */
        add_demo_product(8, "Pepperoni Pizza", "Pizza", 450.0f, 20, 5);
        add_demo_product(8, "Cheese Pizza", "Pizza", 350.0f, 25, 4);
        add_demo_product(8, "BBQ Pizza", "Pizza", 500.0f, 15, 5);
        add_demo_product(8, "Garlic Bread", "Sides", 120.0f, 50, 4);
        add_demo_product(8, "Diet Pepsi", "Drinks", 50.0f, 100, 4);

        /* Restaurant 9: KFC */
        add_demo_product(9, "Chicken Fry", "Fast Food", 130.0f, 100, 5);
        add_demo_product(9, "Chicken Burger", "Fast Food", 200.0f, 50, 5);
        add_demo_product(9, "Fries", "Fast Food", 90.0f, 80, 4);
        add_demo_product(9, "Fried Rice", "Fast Food", 150.0f, 40, 4);
        add_demo_product(9, "Cold Cola", "Drinks", 50.0f, 150, 4);

        /* Restaurant 10: BFC */
        add_demo_product(10, "Chicken Fry", "Fast Food", 120.0f, 100, 4);
        add_demo_product(10, "Burger", "Fast Food", 170.0f, 40, 4);
        add_demo_product(10, "Fries", "Fast Food", 80.0f, 80, 4);
        add_demo_product(10, "Nuggets", "Fast Food", 110.0f, 60, 4);
        add_demo_product(10, "Diet Pepsi", "Drinks", 50.0f, 100, 4);

        /* Restaurant 11: Bhai Bhai Restaurant */
        add_demo_product(11, "Vat (Rice)", "Bangla Food", 40.0f, 200, 5);
        add_demo_product(11, "Vorta", "Bangla Food", 30.0f, 150, 4);
        add_demo_product(11, "Dal", "Bangla Food", 20.0f, 150, 5);
        add_demo_product(11, "Chicken Fry", "Bangla Food", 150.0f, 50, 4);
        add_demo_product(11, "Beef Bhuna", "Bangla Food", 200.0f, 40, 5);

        /* Restaurant 12: Mayer Dua Restaurant */
        add_demo_product(12, "Vat (Rice)", "Bangla Food", 40.0f, 200, 4);
        add_demo_product(12, "Vorta", "Bangla Food", 30.0f, 100, 4);
        add_demo_product(12, "Dal", "Bangla Food", 20.0f, 100, 4);
        add_demo_product(12, "Fish Curry", "Bangla Food", 160.0f, 30, 5);
        add_demo_product(12, "Mutton", "Bangla Food", 250.0f, 20, 5);

        /* Restaurant 13: Jelian Restaurant */
        add_demo_product(13, "Fried Rice", "Chinese", 180.0f, 50, 5);
        add_demo_product(13, "Chicken Fry", "Chinese", 110.0f, 60, 4);
        add_demo_product(13, "Mixed Veg", "Chinese", 120.0f, 40, 4);
        add_demo_product(13, "Thai Soup", "Chinese", 150.0f, 30, 5);
        add_demo_product(13, "Wonton", "Chinese", 100.0f, 40, 4);

        /* Restaurant 14: Taaza */
        add_demo_product(14, "Biriyani", "Bangla Food", 220.0f, 60, 5);
        add_demo_product(14, "Borhani", "Drinks", 60.0f, 100, 5);
        add_demo_product(14, "Chicken Roast", "Bangla Food", 140.0f, 40, 4);
        add_demo_product(14, "Beef Rezala", "Bangla Food", 210.0f, 30, 5);
        add_demo_product(14, "Salad", "Sides", 30.0f, 50, 4);

        /* Restaurant 15: Food Village */
        add_demo_product(15, "Biriyani", "Bangla Food", 200.0f, 50, 4);
        add_demo_product(15, "Chicken Fry", "Fast Food", 100.0f, 60, 4);
        add_demo_product(15, "Fried Rice", "Chinese", 160.0f, 40, 4);
        add_demo_product(15, "Thai Soup", "Chinese", 140.0f, 30, 4);
        add_demo_product(15, "Cold Cola", "Drinks", 50.0f, 100, 4);

        /* Restaurant 16: Deshi Hotel */
        add_demo_product(16, "Vat (Rice)", "Bangla Food", 35.0f, 150, 4);
        add_demo_product(16, "Vorta", "Bangla Food", 25.0f, 100, 4);
        add_demo_product(16, "Dal", "Bangla Food", 20.0f, 100, 4);
        add_demo_product(16, "Egg Curry", "Bangla Food", 60.0f, 50, 4);
        add_demo_product(16, "Ruti", "Bangla Food", 15.0f, 200, 4);
    }
    
    if (couponCount == 0) {
        ensure_coupon_cap();
        snprintf(coupons[couponCount].code, sizeof(coupons[couponCount].code), "%s", "WELCOME10");
        coupons[couponCount].discount_percent = 10.0f;
        coupons[couponCount].active = 1;
        snprintf(coupons[couponCount].description, sizeof(coupons[couponCount].description), "%s", "Welcome discount for new users");
        couponCount++;
        
        ensure_coupon_cap();
        snprintf(coupons[couponCount].code, sizeof(coupons[couponCount].code), "%s", "FESTIVAL20");
        coupons[couponCount].discount_percent = 20.0f;
        coupons[couponCount].active = 1;
        snprintf(coupons[couponCount].description, sizeof(coupons[couponCount].description), "%s", "Festive season 20%% off");
        couponCount++;
    }
    save_all();
}

static void load_all(void) {
    load_users();
    load_products();
    load_orders();
    load_cart();
    load_reviews();
    load_coupons();
    load_settings();
    load_help();
    seed_defaults_if_needed();
}

/* ------------------------- Status / display helpers ------------------------- */

static const char *role_name(int role) {
    switch (role) {
    case ROLE_ADMIN: return "Admin";
    case ROLE_CUSTOMER: return "Customer";
    case ROLE_RESTAURANT: return "Restaurant";
    case ROLE_RIDER: return "Rider";
    default: return "Guest/Unknown";
    }
}

static const char *status_name(int st) {
    if (st >= 0 && st <= 6) return orderStatusText[st];
    return "Unknown";
}

static void print_order_timeline(int status) {
    if (status == ST_CANCELLED) {
        printf(CLR_RED "-----------------------------------------------------------------\n" CLR_RESET);
        printf(CLR_RED "O----------O----------O----------O----------O----------O [CANCELLED]\n" CLR_RESET);
        printf("%-11s%-11s%-11s%-11s%-11s%-11s\n",
               "Pending", "Confirmed", "Preparing", "Ready", "Out", "Delivered");
        printf(CLR_RED "-----------------------------------------------------------------\n" CLR_RESET);
        return;
    }

    printf(CLR_MAGENTA "-----------------------------------------------------------------\n" CLR_RESET);
    for (int i = 0; i <= 5; i++) {
        if (status >= i) printf(CLR_GREEN "O" CLR_RESET);
        else printf(CLR_DIM "o" CLR_RESET);
        if (i < 5) {
            if (status > i) printf(CLR_GREEN "----------" CLR_RESET);
            else printf(CLR_DIM "----------" CLR_RESET);
        }
    }
    printf("\n");
    printf("%-11s%-11s%-11s%-11s%-11s%-11s\n",
           "Pending", "Confirmed", "Preparing", "Ready", "Out", "Delivered");
    printf(CLR_MAGENTA "-----------------------------------------------------------------\n" CLR_RESET);
}

static float product_avg_rating(const Product *p) {
    if (!p || p->rating_count <= 0) return 0.0f;
    return p->rating_sum / (float)p->rating_count;
}

static void get_rating_string(const Product *p, char *buf, size_t sz) {
    if (!p || p->rating_count <= 0) {
        snprintf(buf, sz, "Unrated");
    } else {
        float avg = product_avg_rating(p);
        // %g drops trailing zeros resulting in clear integer (4) or exact float (4.5) format
        snprintf(buf, sz, "%g/5 \xE2\x98\x85", avg); 
    }
}

/* ------------------------- Cart helpers ------------------------- */

static int cart_index_for_customer_product(int customerId, int productId) {
    for (int i = 0; i < cartCount; i++) {
        if (cart[i].customer_id == customerId && cart[i].product_id == productId) return i;
    }
    return -1;
}

static int cart_count_for_customer(int customerId) {
    int c = 0;
    for (int i = 0; i < cartCount; i++) if (cart[i].customer_id == customerId) c++;
    return c;
}

static void cart_remove_customer_index(int customerId, int productId) {
    for (int i = 0; i < cartCount; i++) {
        if (cart[i].customer_id == customerId && cart[i].product_id == productId) {
            for (int j = i; j < cartCount - 1; j++) cart[j] = cart[j + 1];
            cartCount--;
            return;
        }
    }
}

static void cart_clear_customer(int customerId) {
    int w = 0;
    for (int i = 0; i < cartCount; i++) {
        if (cart[i].customer_id != customerId) cart[w++] = cart[i];
    }
    cartCount = w;
}

static int cart_restriction_ok(int customerId, int restaurantId) {
    for (int i = 0; i < cartCount; i++) {
        if (cart[i].customer_id == customerId) {
            Product *p = find_product_by_id(cart[i].product_id);
            if (p && p->restaurant_id != restaurantId) return 0;
        }
    }
    return 1;
}

/* ------------------------- Order / Review helpers ------------------------- */

static void credit_on_delivery(Order *o) {
    User *rest = find_user_by_id(o->restaurant_id);
    User *rider = find_user_by_id(o->rider_id);
    if (rest) {
        float restaurant_share = o->subtotal * (1.0f - settings.platform_commission);
        rest->balance += restaurant_share;
    }
    if (rider) rider->balance += o->delivery_fee;
}

static void restore_stock_for_order(const Order *o) {
    for (int i = 0; i < o->item_count; i++) {
        Product *p = find_product_by_id(o->items[i].product_id);
        if (p) p->stock += o->items[i].quantity;
    }
}

static void deduct_stock_for_items(const OrderItem *items, int itemCount) {
    for (int i = 0; i < itemCount; i++) {
        Product *p = find_product_by_id(items[i].product_id);
        if (p) p->stock -= items[i].quantity;
    }
}

static int has_delivered_product(int customer_id, int product_id) {
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].customer_id == customer_id && orders[i].status == ST_DELIVERED) {
            for (int j = 0; j < orders[i].item_count; j++) {
                if (orders[i].items[j].product_id == product_id) return 1;
            }
        }
    }
    return 0;
}

static int already_rated(int customer_id, int product_id) {
    for (int i = 0; i < reviewCount; i++) {
        if (reviews[i].customer_id == customer_id && reviews[i].product_id == product_id) return 1;
    }
    return 0;
}

/* ------------------------- AUTH & HELP ------------------------- */

static void submit_help_request(void) {
    banner("Help & Support");
    printf("Please provide your details so we can assist you.\n\n");

    ensure_help_cap();
    HelpReq *h = &helps[helpCount];
    memset(h, 0, sizeof(*h));
    h->id = next_help_id();
    h->user_id = sessionUserId; 

    printf("Select your role:\n 1. Admin\n 2. Customer\n 3. Restaurant\n 4. Rider\n 0. Not Registered\n");
    h->role = read_int("Choice: ");
    if (h->role < 0 || h->role > 4) { err_msg("Invalid choice."); wait_enter(); return; }

    read_line("Account Email / Identifier: ", h->identifier, sizeof(h->identifier));
    sanitize_pipe(h->identifier);

    read_line("Issue Title: ", h->title, sizeof(h->title));
    sanitize_pipe(h->title);

    read_line("Full Description: ", h->description, sizeof(h->description));
    sanitize_pipe(h->description);

    h->status = 0; 
    time_t t = time(NULL);
    struct tm *tmv = localtime(&t);
    if (tmv) snprintf(h->date, sizeof(h->date), "%04d-%02d-%02d", tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday);
    else snprintf(h->date, sizeof(h->date), "Unknown");

    helpCount++;
    save_help();
    append_log("Help request submitted");

    ok_msg("Help request submitted successfully.");
    printf(CLR_YELLOW "If not resolved, please contact via call or email.\n" CLR_RESET);
    wait_enter();
}

static void register_user(int role) {
    if (role == ROLE_ADMIN) {
        err_msg("Admin registration is disabled for security.");
        wait_enter();
        return;
    }

    banner("Create New Account");

    User u;
    memset(&u, 0, sizeof(u));
    u.id = next_user_id();
    u.role = role;
    u.active = 1;
    if (role == ROLE_RESTAURANT) u.online = 1; // Default newly registered restaurants to OPEN

    if (role == ROLE_RESTAURANT) read_line("Restaurant Name: ", u.name, sizeof(u.name));
    else read_line("Full Name: ", u.name, sizeof(u.name));

    read_line("Email: ", u.email, sizeof(u.email));
    if (!validate_email(u.email) || find_user_by_email_any(u.email)) {
        err_msg("Email is invalid or already used.");
        wait_enter();
        return;
    }

    read_line("Password (min 6 chars): ", u.password, sizeof(u.password));
    if (!validate_password(u.password)) {
        err_msg("Password is too short.");
        wait_enter();
        return;
    }

    read_line("Phone: ", u.phone, sizeof(u.phone));
    if (!validate_phone(u.phone)) {
        err_msg("Phone looks invalid.");
        wait_enter();
        return;
    }

    read_line("Address: ", u.address, sizeof(u.address));

    ensure_user_cap();
    users[userCount++] = u;
    save_users();
    append_log("New user registered");
    loading("Registering account");
    ok_msg("Registration successful.");
    wait_enter();
}

static int login_user(int expected_role) {
    banner("Secure Login");

    char email[MAX_EMAIL], pw[MAX_PASS];
    read_line("Email: ", email, sizeof(email));
    read_line("Password: ", pw, sizeof(pw));

    User *u = find_user_by_email_any(email);
    if (!u || strcmp(u->password, pw) != 0) {
        err_msg("Invalid login credentials.");
        wait_enter();
        return 0;
    }

    if (!u->active) {
        err_msg("Your account has been disabled. Please contact admin.");
        wait_enter();
        return 0;
    }

    if (u->role != expected_role) {
        err_msg("Account exists but is not registered for this role portal.");
        wait_enter();
        return 0;
    }

    sessionUserId = u->id;
    append_log("User logged in");
    loading("Authenticating");
    ok_msg("Login successful.");
    return u->role;
}

static void logout_user(void) {
    sessionUserId = 0;
    cartCount = 0;
}

/* ------------------------- CUSTOMER UI ------------------------- */

static void show_products_table(int restaurant_id, const char *filterKeyword) {
    printf(CLR_CYAN "=================================================================================\n" CLR_RESET);
    printf("%-5s | %-20s | %-20s | %-8s | %-8s | %-10s\n", "ID", "Item", "Restaurant", "Price", "Stock", "Rating");
    printf(CLR_CYAN "=================================================================================\n" CLR_RESET);
    for (int i = 0; i < productCount; i++) {
        Product *p = &products[i];
        if (!p->active || p->stock <= 0) continue;
        if (restaurant_id > 0 && p->restaurant_id != restaurant_id) continue;

        // Fetch valid and active restaurant
        User *rest = find_user_by_id(p->restaurant_id);
        if (!rest || !rest->active || !rest->online) continue;

        const char *rest_name = rest ? rest->name : "Unknown";

        if (filterKeyword && *filterKeyword) {
            // Checks item name, its category internally, or the restaurant's name
            if (!contains_case_insensitive(p->name, filterKeyword) && 
                !contains_case_insensitive(p->category, filterKeyword) &&
                !contains_case_insensitive(rest_name, filterKeyword))
                continue;
        }
        
        char ratingBuf[32];
        get_rating_string(p, ratingBuf, sizeof(ratingBuf));
        
        printf("%-5d | %-20.20s | %-20.20s | %-8.2f | %-8d | %-10s\n",
               p->id, p->name, rest_name, p->price, p->stock, ratingBuf);
    }
}

static void add_item_to_cart_logic(int customerId, int pid) {
    Product *p = find_product_by_id(pid);
    if (!p) { err_msg("Invalid product."); wait_enter(); return; }

    User *rest = find_user_by_id(p->restaurant_id);
    if (!rest || !rest->active || !rest->online) {
        err_msg("This restaurant is currently closed. Cannot order.");
        wait_enter();
        return;
    }

    printf(CLR_GREEN "\nSelected: %s from %s\n" CLR_RESET, p->name, rest->name);

    int qty = read_int("Quantity: ");
    if (qty <= 0 || qty > p->stock) { err_msg("Invalid quantity or insufficient stock."); wait_enter(); return; }

    if (!cart_restriction_ok(customerId, p->restaurant_id)) {
        err_msg("Cart can contain items from only one restaurant. Clear cart first.");
        wait_enter();
        return;
    }

    int idx = cart_index_for_customer_product(customerId, pid);
    if (idx >= 0) {
        if (cart[idx].quantity + qty > p->stock) {
            err_msg("Not enough stock for that quantity.");
            wait_enter();
            return;
        }
        cart[idx].quantity += qty;
        cart[idx].subtotal = cart[idx].quantity * p->price;
    } else {
        ensure_cart_cap();
        cart[cartCount].customer_id = customerId;
        cart[cartCount].product_id = pid;
        cart[cartCount].quantity = qty;
        cart[cartCount].subtotal = qty * p->price;
        cartCount++;
    }

    save_cart();
    ok_msg("Item added to cart.");
    append_log("Customer added cart item");
    wait_enter();
}

static void customer_browse_restaurants(int customerId) {
    banner("Browse Restaurants");
    printf("%-5s | %-30s | %-25s\n", "ID", "Restaurant Name", "Address");
    printf("------------------------------------------------------------------\n");

    int found = 0;
    for (int i = 0; i < userCount; i++) {
        // Enforce Restaurant is OPEN (online = 1)
        if (users[i].role == ROLE_RESTAURANT && users[i].active && users[i].online) {
            printf("%-5d | %-30.30s | %-25.25s\n", users[i].id, users[i].name, users[i].address);
            found = 1;
        }
    }

    if (!found) {
        warn_msg("No restaurants are currently open.");
        wait_enter();
        return;
    }

    int rid = read_int("\nEnter Restaurant ID to view menu (0 to go back): ");
    if (rid <= 0) return;

    User *rest = find_user_by_id(rid);
    if (!rest || rest->role != ROLE_RESTAURANT || !rest->online) {
        err_msg("Invalid or closed restaurant selection.");
        wait_enter();
        return;
    }

    char menuTitle[100];
    snprintf(menuTitle, sizeof(menuTitle), "Menu: %s", rest->name);
    banner(menuTitle);

    show_products_table(rid, NULL);

    int pid = read_int("\nEnter Product ID to add to cart (0 to cancel): ");
    if (pid > 0) {
        Product *p = find_product_by_id(pid);
        if (p && p->restaurant_id == rid) add_item_to_cart_logic(customerId, pid);
        else { err_msg("Product does not belong to this restaurant or is invalid."); wait_enter(); }
    }
}

static void customer_search_food(void) {
    banner("Search Food");
    char q[128];
    read_line("Keyword: ", q, sizeof(q));
    show_products_table(0, q);

    int pid = read_int("\nEnter product ID to add to cart (0 to cancel): ");
    if (pid > 0) add_item_to_cart_logic(sessionUserId, pid);
}

static void customer_view_coupons(void) {
    banner("Available Coupons");
    printf("%-15s | %-9s | %-45s\n", "Coupon Code", "Discount", "Description");
    printf("------------------------------------------------------------------------------\n");
    int found = 0;
    for (int i = 0; i < couponCount; i++) {
        if (coupons[i].active) {
            printf("%-15s | %-8.0f%% | %-45.45s\n", coupons[i].code, coupons[i].discount_percent, coupons[i].description);
            found = 1;
        }
    }
    if (!found) warn_msg("No active coupons available right now.");
    wait_enter();
}

static void customer_view_cart(int customerId) {
    banner("My Cart");
    int found = 0;
    float total = 0.0f;
    printf("%-5s | %-24s | %-6s | %-10s\n", "ID", "Item", "Qty", "Subtotal");
    printf("--------------------------------------------------------------\n");
    for (int i = 0; i < cartCount; i++) {
        if (cart[i].customer_id != customerId) continue;
        Product *p = find_product_by_id(cart[i].product_id);
        if (!p) continue;
        printf("%-5d | %-24.24s | %-6d | %-10.2f\n", p->id, p->name, cart[i].quantity, cart[i].subtotal);
        total += cart[i].subtotal;
        found = 1;
    }
    if (!found) warn_msg("Cart is empty.");
    else printf("\nTotal (items only): %.2f\n", total);
}

static void customer_checkout(void) {
    int customerId = sessionUserId;
    User *me = current_user();
    if (!me) return;

    printf("\n" CLR_MAGENTA "+------------------------------------------------------------------------------+\n" CLR_RESET);
    printf(CLR_MAGENTA "|" CLR_BOLD CLR_CYAN " %-76s " CLR_RESET CLR_MAGENTA "|\n" CLR_RESET, "Checkout Process");
    printf(CLR_MAGENTA "+------------------------------------------------------------------------------+\n\n" CLR_RESET);

    int itemCount = cart_count_for_customer(customerId);
    if (itemCount == 0) {
        warn_msg("Your cart is empty.");
        wait_enter();
        return;
    }

    OrderItem *items = (OrderItem *)calloc((size_t)itemCount, sizeof(OrderItem));
    if (!items) exit(1);

    int restaurantId = 0;
    int k = 0;
    float subtotal = 0.0f;

    printf("%-5s | %-24s | %-6s | %-10s\n", "ID", "Item", "Qty", "Subtotal");
    printf("--------------------------------------------------------------\n");

    for (int i = 0; i < cartCount; i++) {
        if (cart[i].customer_id != customerId) continue;
        Product *p = find_product_by_id(cart[i].product_id);
        if (!p) continue;
        if (restaurantId == 0) restaurantId = p->restaurant_id;
        items[k].product_id = p->id;
        items[k].quantity = cart[i].quantity;
        items[k].unit_price = p->price;
        items[k].subtotal = (float)cart[i].quantity * p->price;
        subtotal += items[k].subtotal;
        printf("%-5d | %-24.24s | %-6d | %-10.2f\n", p->id, p->name, cart[i].quantity, items[k].subtotal);
        k++;
    }

    if (k == 0) { free(items); warn_msg("Nothing to checkout."); wait_enter(); return; }

    printf("\n[ Available Coupons ]\n");
    for (int i = 0; i < couponCount; i++) {
        if (coupons[i].active) {
            printf("- %s: %.0f%% off (%s)\n", coupons[i].code, coupons[i].discount_percent, coupons[i].description);
        }
    }

    char couponCode[MAX_CODE];
    read_line("\nEnter coupon code (leave blank if none): ", couponCode, sizeof(couponCode));

    float discount = 0.0f;
    if (!is_blank(couponCode)) {
        Coupon *c = find_coupon(couponCode);
        if (c) discount = subtotal * (c->discount_percent / 100.0f);
        else warn_msg("Coupon not found or inactive.");
    }

    char address[MAX_ADDR];
    read_line("Delivery address (leave blank for profile address): ", address, sizeof(address));
    if (is_blank(address)) snprintf(address, sizeof(address), "%s", me->address);

    printf("\nPayment method:\n");
    printf(" 1. Cash on Delivery\n 2. Card\n 3. Mobile Wallet\n");
    int pm = read_int("Choice: ");
    const char *payment = "Cash on Delivery";
    if (pm == 2) payment = "Card";
    else if (pm == 3) payment = "Mobile Wallet";

    float tax = subtotal * settings.tax_rate;
    float delivery = settings.delivery_fee;
    float final = subtotal + tax + delivery - discount;

    printf("\n%sOrder Summary%s\n", CLR_BOLD, CLR_RESET);
    printf("Subtotal   : %.2f\n", subtotal);
    printf("Tax        : %.2f\n", tax);
    printf("Delivery   : %.2f\n", delivery);
    printf("Discount   -: %.2f\n", discount);
    printf(CLR_GREEN "Final Total : %.2f\n" CLR_RESET, final);

    char confirm[16];
    read_line("Place order now? (y/n): ", confirm, sizeof(confirm));
    if (!(confirm[0] == 'y' || confirm[0] == 'Y')) { free(items); return; }

    for (int i = 0; i < k; i++) {
        Product *p = find_product_by_id(items[i].product_id);
        if (!p || p->stock < items[i].quantity) {
            err_msg("Stock changed. Checkout cancelled.");
            free(items); wait_enter(); return;
        }
    }

    deduct_stock_for_items(items, k);

    ensure_order_cap();
    Order *o = &orders[orderCount++];
    memset(o, 0, sizeof(*o));
    o->id = next_order_id();
    o->customer_id = customerId;
    o->restaurant_id = restaurantId;
    o->rider_id = 0;
    o->status = ST_PENDING;
    o->item_count = k;
    o->items = items;
    o->subtotal = subtotal;
    o->tax = tax;
    o->delivery_fee = delivery;
    o->discount = discount;
    o->final_amount = final;
    snprintf(o->address, sizeof(o->address), "%s", address);
    snprintf(o->payment, sizeof(o->payment), "%s", payment);

    time_t t = time(NULL);
    struct tm *tmv = localtime(&t);
    if (tmv) {
        snprintf(o->date, sizeof(o->date), "%04d-%02d-%02d %02d:%02d:%02d",
                 tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday,
                 tmv->tm_hour, tmv->tm_min, tmv->tm_sec);
    } else {
        snprintf(o->date, sizeof(o->date), "Unknown");
    }

    cart_clear_customer(customerId);
    save_all();
    append_log("Order placed");
    loading("Placing order");

    banner("Order Placed");
    ok_msg("Your order was placed successfully.");

    printf("\n%sDigital Receipt%s\n", CLR_BOLD, CLR_RESET);
    printf("+----------------------------------------------+\n");
    printf("| Order ID   : %-31d |\n", o->id);
    User *rest = find_user_by_id_any(o->restaurant_id);
    char rest_name[64];
    snprintf(rest_name, sizeof(rest_name), "%s", (rest && rest->role == ROLE_RESTAURANT) ? rest->name : "Unknown");
    printf("| Restaurant : %-31.31s |\n", rest_name);
    printf("| Date       : %-31.31s |\n", o->date);
    printf("| Amount     : %-31.2f |\n", o->final_amount);
    printf("| Payment    : %-31.31s |\n", o->payment);
    printf("+----------------------------------------------+\n");

    wait_enter();
}

static void customer_track_orders(void) {
    User *me = current_user();
    banner("My Orders");
    printf("%-6s | %-15s | %-10s | %-15s | %-10s\n", "ID", "Restaurant", "Total", "Status", "Rider");
    printf("--------------------------------------------------------------------\n");
    int found = 0;
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].customer_id != sessionUserId) continue;
        User *rest = find_user_by_id_any(orders[i].restaurant_id);
        User *rider = find_user_by_id_any(orders[i].rider_id);
        printf("#%-5d | %-15.15s | %-10.2f | %-15s | %-10s\n",
               orders[i].id,
               (rest && rest->role == ROLE_RESTAURANT) ? rest->name : "Unknown",
               orders[i].final_amount,
               status_name(orders[i].status),
               rider ? rider->name : "-");
        found = 1;
    }

    if (!found) { warn_msg("You have no orders yet."); wait_enter(); return; }

    int oid = read_int("\nEnter order ID for details (0 to back): ");
    if (oid <= 0) return;

    Order *o = find_order_by_id(oid);
    if (!o || o->customer_id != sessionUserId) {
        err_msg("Order not found.");
        wait_enter();
        return;
    }

    banner("Order Details");

    printf("--------------------------------------------------\n");
    printf("Customer: %s\n", me ? me->name : "Me");

    User *rest = find_user_by_id_any(o->restaurant_id);
    printf("Restaurant: %s\n", (rest && rest->role == ROLE_RESTAURANT) ? rest->name : "Unknown");

    printf("Status: %s\n", status_name(o->status));
    printf("Address: %s\n", o->address);
    printf("Payment: %s\n", o->payment);
    printf("--------------------------------------------------\n");

    print_order_timeline(o->status);

    printf("\n--------------------------------------------------\n");
    printf("Items:\n");

    for (int j = 0; j < o->item_count; j++) {
        Product *p = find_product_by_id_any(o->items[j].product_id);
        printf("- %s x%d (%.2f)\n",
               p ? p->name : "Item",
               o->items[j].quantity,
               o->items[j].subtotal);
    }

    printf("--------------------------------------------------\n");

    if (o->status == ST_PENDING) {
        char ans[8];
        read_line("Cancel this order? (y/n): ", ans, sizeof(ans));
        if (ans[0] == 'y' || ans[0] == 'Y') {
            o->status = ST_CANCELLED;
            restore_stock_for_order(o);
            save_all();
            ok_msg("Order cancelled.");
            append_log("Customer cancelled order");
        }
    }
    wait_enter();
}

static void customer_review_food(void) {
    banner("Rate & Review Food");
    int pid = read_int("Product ID you wish to review (0 to back): ");
    if (pid <= 0) return;
    
    Product *p = find_product_by_id(pid);
    if (!p) { err_msg("Invalid product."); wait_enter(); return; }

    if (!has_delivered_product(sessionUserId, pid)) {
        err_msg("You can only rate items from successfully delivered orders.");
        wait_enter();
        return;
    }

    if (already_rated(sessionUserId, pid)) {
        err_msg("You have already submitted a review for this product.");
        wait_enter();
        return;
    }

    int rating = read_int("Rating (1-5, Integer only): ");
    if (rating < 1 || rating > 5) {
        err_msg("Rating must be an integer between 1 and 5.");
        wait_enter();
        return;
    }

    char comment[MAX_COMMENT];
    read_line("Comment: ", comment, sizeof(comment));
    sanitize_pipe(comment);

    ensure_review_cap();
    Review *r = &reviews[reviewCount];
    memset(r, 0, sizeof(*r));

    r->id = next_review_id();
    r->product_id = pid;
    r->customer_id = sessionUserId;
    r->rating = rating;
    snprintf(r->comment, sizeof(r->comment), "%s", comment);

    time_t t = time(NULL);
    struct tm *tmv = localtime(&t);
    if (tmv) snprintf(r->date, sizeof(r->date), "%04d-%02d-%02d", tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday);
    else snprintf(r->date, sizeof(r->date), "Unknown");

    p->rating_sum += (float)rating;
    p->rating_count++;

    reviewCount++;
    save_all();
    ok_msg("Thank you! Review saved successfully.");
    wait_enter();
}

static void customer_update_profile(void) {
    User *me = current_user();
    if (!me) return;
    banner("Update Profile");

    char buf[256];
    printf("Current name: %s\n", me->name);
    read_line("New name (blank to keep): ", buf, sizeof(buf));
    if (!is_blank(buf)) safe_copy(me->name, sizeof(me->name), buf);

    printf("Current phone: %s\n", me->phone);
    read_line("New phone (blank to keep): ", buf, sizeof(buf));
    if (!is_blank(buf) && validate_phone(buf)) safe_copy(me->phone, sizeof(me->phone), buf);

    printf("Current address: %s\n", me->address);
    read_line("New address (blank to keep): ", buf, sizeof(buf));
    if (!is_blank(buf)) safe_copy(me->address, sizeof(me->address), buf);

    save_users();
    ok_msg("Profile updated.");
    wait_enter();
}

static void customer_menu(void) {
    while (sessionUserId) {
        User *me = current_user();
        if (!me) return;
        banner("Customer Dashboard");
        printf(CLR_CYAN "Welcome to TERMINAL EATS, %s\n\n" CLR_RESET, me->name);
        printf(" 1. Browse Restaurants\n");
        printf(" 2. Search Food\n");
        printf(" 3. View Active Coupons\n");
        printf(" 4. View Cart / Checkout\n");
        printf(" 5. My Orders\n");
        printf(" 6. Rate & Review Food\n");
        printf(" 7. Update Profile\n");
        printf(" 0. Logout\n");
        int ch = read_int("Choice: ");

        if (ch == 1) {
            customer_browse_restaurants(sessionUserId);
        } else if (ch == 2) {
            customer_search_food();
        } else if (ch == 3) {
            customer_view_coupons();
        } else if (ch == 4) {
            customer_view_cart(sessionUserId);
            printf("\n 1. Remove item\n 2. Clear cart\n 3. Checkout\n 0. Back\n");
            int c = read_int("Choice: ");
            if (c == 1) {
                int pid = read_int("Enter product ID to remove: ");
                cart_remove_customer_index(sessionUserId, pid);
                save_cart();
                ok_msg("Item removed if it existed.");
                wait_enter();
            } else if (c == 2) {
                cart_clear_customer(sessionUserId);
                save_cart();
                ok_msg("Cart cleared.");
                wait_enter();
            } else if (c == 3) {
                customer_checkout();
            } else if (c == 0) {
                continue;
            }
        } else if (ch == 5) {
            customer_track_orders();
        } else if (ch == 6) {
            customer_review_food();
        } else if (ch == 7) {
            customer_update_profile();
        } else if (ch == 0) {
            save_cart();
            logout_user();
            return;
        } else {
            err_msg("Invalid choice.");
            wait_enter();
        }
    }
}

/* ------------------------- RESTAURANT ------------------------- */

static void restaurant_add_product(User *me) {
    Product p;
    memset(&p, 0, sizeof(p));
    p.id = next_product_id();
    p.restaurant_id = me->id;
    p.active = 1;
    read_line("Food name: ", p.name, sizeof(p.name));
    read_line("Category: ", p.category, sizeof(p.category));
    p.price = read_float("Price: ");
    p.stock = read_int("Stock: ");
    p.prep_time = read_int("Preparation time (minutes): ");
    if (p.stock < 0) p.stock = 0;
    if (p.price < 0) p.price = 0;
    ensure_product_cap();
    products[productCount++] = p;
    save_products();
    append_log("Restaurant added product");
    ok_msg("Food item added.");
    wait_enter();
}

static void restaurant_edit_product(User *me) {
    int pid = read_int("Product ID: ");
    Product *p = find_product_by_id(pid);
    if (!p || p->restaurant_id != me->id) { err_msg("Not found."); wait_enter(); return; }
    char buf[256];
    printf("Current name: %s\n", p->name);
    read_line("New name (blank keep): ", buf, sizeof(buf));
    if (!is_blank(buf)) safe_copy(p->name, sizeof(p->name), buf);
    printf("Current category: %s\n", p->category);
    read_line("New category (blank keep): ", buf, sizeof(buf));
    if (!is_blank(buf)) safe_copy(p->category, sizeof(p->category), buf);
    printf("Current price: %.2f\n", p->price);
    read_line("New price (blank keep): ", buf, sizeof(buf));
    if (!is_blank(buf)) p->price = (float)atof(buf);
    printf("Current stock: %d\n", p->stock);
    read_line("New stock (blank keep): ", buf, sizeof(buf));
    if (!is_blank(buf)) p->stock = atoi(buf);
    save_products();
    ok_msg("Product updated.");
    wait_enter();
}

static void restaurant_delete_product(User *me) {
    int pid = read_int("Product ID: ");
    Product *p = find_product_by_id(pid);
    if (!p || p->restaurant_id != me->id) { err_msg("Not found."); wait_enter(); return; }
    p->active = 0;
    save_products();
    ok_msg("Product deactivated.");
    wait_enter();
}

static void restaurant_view_orders(User *me) {
    banner("Restaurant Orders");
    printf("%-6s | %-10s | %-10s | %-14s | %-8s\n", "ID", "Customer", "Total", "Status", "Rider");
    printf("-----------------------------------------------------------------\n");
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].restaurant_id != me->id) continue;
        User *cu = find_user_by_id(orders[i].customer_id);
        User *ri = find_user_by_id(orders[i].rider_id);
        printf("#%-5d | %-10s | %-10.2f | %-14s | %-8s\n",
               orders[i].id, cu ? cu->name : "-", orders[i].final_amount, status_name(orders[i].status),
               ri ? ri->name : "-");
    }

    int oid = read_int("\nOrder ID to update (0 = back): ");
    if (oid <= 0) return;
    Order *o = find_order_by_id(oid);
    if (!o || o->restaurant_id != me->id) { err_msg("Order not found."); wait_enter(); return; }

    banner("Update Order Status");
    print_order_timeline(o->status);
    printf(" 1. Confirm\n 2. Preparing\n 3. Ready\n 4. Cancel\n 0. Back\n");
    int ch = read_int("Choice: ");
    if (ch == 1) o->status = ST_CONFIRMED;
    else if (ch == 2) o->status = ST_PREPARING;
    else if (ch == 3) o->status = ST_READY;
    else if (ch == 4) {
        if (o->status == ST_PENDING || o->status == ST_CONFIRMED) {
            o->status = ST_CANCELLED;
            restore_stock_for_order(o);
        } else {
            err_msg("Too late to cancel this order."); wait_enter(); return;
        }
    } else if (ch == 0) { return; }
    else { err_msg("Invalid action."); wait_enter(); return; }

    save_all();
    ok_msg("Order updated.");
    wait_enter();
}

static void restaurant_menu(void) {
    while (sessionUserId) {
        User *me = current_user();
        if (!me) return;

        int ongoing_orders = 0;
        for (int i = 0; i < orderCount; i++) {
            if (orders[i].restaurant_id == me->id && orders[i].status >= ST_PENDING && orders[i].status <= ST_OUT) {
                ongoing_orders++;
            }
        }

        banner("Restaurant Dashboard");
        printf(CLR_CYAN "Restaurant : %s\n" CLR_RESET, me->name);
        printf(CLR_YELLOW "Earnings   : $%.2f\n" CLR_RESET, me->balance);
        printf(CLR_GREEN "Ongoing    : %d Orders\n" CLR_RESET, ongoing_orders);
        printf(CLR_CYAN "Status     : %s\n\n" CLR_RESET, me->online ? "OPEN" : "CLOSED");

        printf(" 1. Add food\n");
        printf(" 2. Edit food\n");
        printf(" 3. Delete food\n");
        printf(" 4. View orders\n");
        printf(" 5. Toggle Open/Closed Status\n");
        printf(" 0. Logout\n");
        int ch = read_int("Choice: ");
        if (ch == 1) restaurant_add_product(me);
        else if (ch == 2) restaurant_edit_product(me);
        else if (ch == 3) restaurant_delete_product(me);
        else if (ch == 4) restaurant_view_orders(me);
        else if (ch == 5) {
            me->online = !me->online;
            save_users();
            if (me->online) ok_msg("Restaurant is now OPEN for business.");
            else warn_msg("Restaurant is now CLOSED. Customers cannot place orders.");
            wait_enter();
        }
        else if (ch == 0) { logout_user(); return; }
        else { err_msg("Invalid choice."); wait_enter(); }
    }
}

/* ------------------------- RIDER ------------------------- */

static void rider_view_available(void) {
    User *me = current_user();
    if (!me) return;
    banner("Available Deliveries");
    if (!me->online) { warn_msg("You are offline. Go online first."); wait_enter(); return; }

    printf("%-6s | %-16s | %-14s | %-10s\n", "ID", "Restaurant", "Customer", "Address");
    printf("-----------------------------------------------------------------\n");
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].status != ST_READY || orders[i].rider_id != 0) continue;
        User *rest = find_user_by_id(orders[i].restaurant_id);
        User *cu = find_user_by_id(orders[i].customer_id);
        printf("#%-5d | %-16s | %-14s | %-10.10s\n", orders[i].id,
               rest ? rest->name : "-", cu ? cu->name : "-", orders[i].address);
    }

    int oid = read_int("\nOrder ID to accept (0 = back): ");
    if (oid <= 0) return;
    Order *o = find_order_by_id(oid);
    if (!o || o->status != ST_READY || o->rider_id != 0) { err_msg("Order unavailable."); wait_enter(); return; }
    o->rider_id = me->id;
    o->status = ST_OUT;
    save_all();
    ok_msg("Delivery accepted.");
    append_log("Rider accepted order");
    wait_enter();
}

static void rider_active_delivery(void) {
    User *me = current_user();
    if (!me) return;
    banner("My Deliveries");
    int found = 0;
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].rider_id != me->id) continue;
        printf("Order #%d | %s | %.2f | %s\n",
               orders[i].id, orders[i].date, orders[i].final_amount, status_name(orders[i].status));
        found = 1;
    }

    if (!found) { warn_msg("No assigned deliveries."); wait_enter(); return; }

    int oid = read_int("\nOrder ID to mark delivered (0 = back): ");
    if (oid <= 0) return;
    Order *o = find_order_by_id(oid);
    if (!o || o->rider_id != me->id || o->status != ST_OUT) { err_msg("Invalid order."); wait_enter(); return; }
    o->status = ST_DELIVERED;
    credit_on_delivery(o);
    save_all();
    loading("Completing delivery");
    ok_msg("Order delivered and earnings updated.");
    append_log("Rider delivered order");
    wait_enter();
}

static void rider_menu(void) {
    while (sessionUserId) {
        User *me = current_user();
        if (!me) return;
        banner("Rider Dashboard");
        printf(CLR_CYAN "Rider: %s | Status: %s | Earnings: %.2f\n\n" CLR_RESET,
               me->name, me->online ? "Online" : "Offline", me->balance);
        printf(" 1. Toggle online/offline\n");
        printf(" 2. View available deliveries\n");
        printf(" 3. My active deliveries\n");
        printf(" 0. Logout\n");
        int ch = read_int("Choice: ");
        if (ch == 1) {
            me->online = !me->online;
            save_users();
            ok_msg(me->online ? "You are now online." : "You are now offline.");
            wait_enter();
        } else if (ch == 2) rider_view_available();
        else if (ch == 3) rider_active_delivery();
        else if (ch == 0) { logout_user(); return; }
        else { err_msg("Invalid choice."); wait_enter(); }
    }
}

/* ------------------------- ADMIN ------------------------- */

static void admin_stats(void) {
    banner("System Analytics");
    int delivered = 0, activeUsers = 0, activeProducts = 0;
    float platformRevenue = 0.0f;

    for (int i = 0; i < userCount; i++) if (users[i].active) activeUsers++;
    for (int i = 0; i < productCount; i++) if (products[i].active) activeProducts++;
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].status == ST_DELIVERED) {
            delivered++;
            platformRevenue += orders[i].subtotal * settings.platform_commission;
        }
    }

    printf("Active users       : %d\n", activeUsers);
    printf("Active products    : %d\n", activeProducts);
    printf("Total orders       : %d\n", orderCount);
    printf("Delivered orders   : %d\n", delivered);
    printf("Platform revenue   : %.2f\n", platformRevenue);
    printf("Tax rate           : %.2f%%\n", settings.tax_rate * 100.0f);
    printf("Delivery fee       : %.2f\n", settings.delivery_fee);
    printf("Commission         : %.2f%%\n", settings.platform_commission * 100.0f);
    wait_enter();
}

static void admin_manage_users(void) {
    banner("User Management");
    printf("%-5s | %-11s | %-18s | %-18s | %-6s | %-7s\n", "ID", "Role", "Name", "Email", "On", "Active");
    printf("--------------------------------------------------------------------------------------\n");
    for (int i = 0; i < userCount; i++) {
        printf("%-5d | %-11s | %-18.18s | %-18.18s | %-6d | %-7d\n",
               users[i].id, role_name(users[i].role), users[i].name, users[i].email, users[i].online, users[i].active);
    }

    printf("\n1. Toggle active/inactive\n0. Back\n");
    int ch = read_int("Choice: ");
    if (ch == 1) {
        int id = read_int("Enter user ID: ");
        // FIX: Admin toggle issue patched by using find_user_by_id_any
        User *u = find_user_by_id_any(id);
        if (!u) { err_msg("User not found."); wait_enter(); return; }
        if (u->role == ROLE_ADMIN && u->id == 1) { warn_msg("Primary admin cannot be disabled."); wait_enter(); return; }
        u->active = !u->active;
        save_users();
        ok_msg("User status updated.");
        wait_enter();
    }
}

static void admin_manage_coupons(void) {
    banner("Coupons");
    printf("%-16s | %-10s | %-6s\n", "Code", "Discount%", "Active");
    printf("-------------------------------------------------\n");
    for (int i = 0; i < couponCount; i++)
        printf("%-16s | %-10.2f | %-6d\n", coupons[i].code, coupons[i].discount_percent, coupons[i].active);

    printf("\n1. Add coupon\n2. Toggle coupon\n0. Back\n");
    int ch = read_int("Choice: ");
    if (ch == 1) {
        ensure_coupon_cap();
        Coupon *c = &coupons[couponCount];
        read_line("Code: ", c->code, sizeof(c->code));
        c->discount_percent = read_float("Discount percent: ");
        read_line("Description: ", c->description, sizeof(c->description));
        c->active = 1;
        couponCount++;
        save_coupons();
        ok_msg("Coupon added.");
        wait_enter();
    } else if (ch == 2) {
        char code[MAX_CODE];
        read_line("Enter coupon code: ", code, sizeof(code));
        Coupon *c = find_coupon(code);
        if (!c) { err_msg("Coupon not found."); wait_enter(); return; }
        c->active = !c->active;
        save_coupons();
        ok_msg("Coupon updated.");
        wait_enter();
    }
}

static void admin_manage_settings(void) {
    banner("Platform Settings");
    printf("Current tax rate          : %.4f\n", settings.tax_rate);
    printf("Current delivery fee      : %.2f\n", settings.delivery_fee);
    printf("Current platform commission: %.4f\n", settings.platform_commission);
    printf("\n1. Edit settings\n0. Back\n");
    int ch = read_int("Choice: ");
    if (ch == 1) {
        settings.tax_rate = read_float("Tax rate (e.g. 0.05): ");
        settings.delivery_fee = read_float("Delivery fee: ");
        settings.platform_commission = read_float("Platform commission (e.g. 0.12): ");
        save_settings();
        ok_msg("Settings saved.");
        wait_enter();
    }
}

static void admin_manage_orders(void) {
    banner("All Orders");
    printf("%-6s | %-11s | %-11s | %-10s | %-15s\n", "ID", "Customer", "Restaurant", "Total", "Status");
    printf("-------------------------------------------------------------------------------\n");
    for (int i = 0; i < orderCount; i++) {
        User *cu = find_user_by_id(orders[i].customer_id);
        User *re = find_user_by_id(orders[i].restaurant_id);
        printf("#%-5d | %-11s | %-11s | %-10.2f | %-15s\n",
               orders[i].id, cu ? cu->name : "-", re ? re->name : "-", orders[i].final_amount, status_name(orders[i].status));
    }

    int oid = read_int("\nOrder ID to inspect/update (0 = back): ");
    if (oid <= 0) return;
    Order *o = find_order_by_id(oid);
    if (!o) { err_msg("Order not found."); wait_enter(); return; }

    banner("Order Inspection");
    printf("Order #%d\nStatus: %s\nSubtotal: %.2f\nFinal: %.2f\n", o->id, status_name(o->status), o->subtotal, o->final_amount);
    print_order_timeline(o->status);

    printf("\n1. Set Pending\n2. Set Confirmed\n3. Set Preparing\n4. Set Ready\n5. Set Out\n6. Set Delivered\n7. Set Cancelled\n0. Back\n");
    int ch = read_int("Choice: ");
    if (ch >= 1 && ch <= 7) {
        int prev = o->status;
        o->status = ch - 1;

        if (o->status == ST_CANCELLED && prev != ST_CANCELLED) {
            restore_stock_for_order(o);
        } else if (prev == ST_CANCELLED && o->status != ST_CANCELLED) {
            deduct_stock_for_items(o->items, o->item_count);
        }

        if (o->status == ST_DELIVERED && prev != ST_DELIVERED) {
            credit_on_delivery(o);
        } else if (prev == ST_DELIVERED && o->status != ST_DELIVERED) {
            User *rest = find_user_by_id(o->restaurant_id);
            User *rider = find_user_by_id(o->rider_id);
            if (rest) rest->balance -= (o->subtotal * (1.0f - settings.platform_commission));
            if (rider) rider->balance -= o->delivery_fee;
        }

        save_all();
        ok_msg("Order status updated.");
        wait_enter();
    }
}

static void admin_view_restaurants(void) {
    banner("Registered Restaurants");
    printf("%-5s | %-30s | %-25s\n", "ID", "Restaurant Name", "Address");
    printf("------------------------------------------------------------------\n");

    int found = 0;
    for (int i = 0; i < userCount; i++) {
        if (users[i].role == ROLE_RESTAURANT) {
            printf("%-5d | %-30.30s | %-25.25s\n", users[i].id, users[i].name, users[i].address);
            found = 1;
        }
    }

    if (!found) { warn_msg("No restaurants found in the system."); wait_enter(); return; }

    int rid = read_int("\nEnter Restaurant ID to view its menu (0 to go back): ");
    if (rid <= 0) return;

    User *rest = find_user_by_id(rid);
    if (!rest || rest->role != ROLE_RESTAURANT) { err_msg("Invalid restaurant selection."); wait_enter(); return; }

    char menuTitle[100];
    snprintf(menuTitle, sizeof(menuTitle), "Menu: %s", rest->name);
    banner(menuTitle);

    show_products_table(rid, NULL);
    wait_enter();
}

static void admin_view_help_requests(void) {
    banner("Help Requests");
    printf("%-5s | %-20s | %-25s | %-10s\n", "ID", "Identifier", "Title", "Status");
    printf("--------------------------------------------------------------------------\n");
    int found = 0;
    for (int i = 0; i < helpCount; i++) {
        printf("%-5d | %-20.20s | %-25.25s | %-10s\n", 
               helps[i].id, helps[i].identifier, helps[i].title, 
               helps[i].status == 0 ? CLR_RED"Pending"CLR_RESET : CLR_GREEN"Resolved"CLR_RESET);
        found = 1;
    }
    if (!found) {
        warn_msg("No help requests found.");
        wait_enter();
        return;
    }
    
    int hid = read_int("\nEnter Request ID to view details (0 to back): ");
    if (hid <= 0) return;
    
    HelpReq *h = find_help_by_id(hid);
    if (!h) { err_msg("Request not found."); wait_enter(); return; }
    
    banner("Help Request Details");
    printf("ID         : %d\n", h->id);
    printf("Role       : %s\n", role_name(h->role));
    printf("Identifier : %s\n", h->identifier);
    printf("Date       : %s\n", h->date);
    printf("Status     : %s\n", h->status == 0 ? "Pending" : "Resolved");
    printf("--------------------------------------------------------------------------\n");
    printf("Title      : %s\n", h->title);
    printf("Description:\n%s\n", h->description);
    printf("--------------------------------------------------------------------------\n");
    
    if (h->status == 0) {
        char ans[8];
        read_line("Mark as resolved? (y/n): ", ans, sizeof(ans));
        if (ans[0] == 'y' || ans[0] == 'Y') {
            h->status = 1;
            save_help();
            ok_msg("Marked as resolved.");
        }
    }
    wait_enter();
}

static void admin_menu(void) {
    while (sessionUserId) {
        banner("Admin Dashboard");
        printf(" 1. System analytics\n");
        printf(" 2. Manage users\n");
        printf(" 3. Manage orders\n");
        printf(" 4. Manage coupons\n");
        printf(" 5. Platform settings\n");
        printf(" 6. View restaurants & menus\n");
        printf(" 7. View Help Requests\n");
        printf(" 0. Logout\n");
        int ch = read_int("Choice: ");
        if (ch == 1) admin_stats();
        else if (ch == 2) admin_manage_users();
        else if (ch == 3) admin_manage_orders();
        else if (ch == 4) admin_manage_coupons();
        else if (ch == 5) admin_manage_settings();
        else if (ch == 6) admin_view_restaurants();
        else if (ch == 7) admin_view_help_requests();
        else if (ch == 0) { logout_user(); return; }
        else { err_msg("Invalid choice."); wait_enter(); }
    }
}

/* ------------------------- CONTRIBUTION ------------------------- */
static void show_contribution(void) {
    banner("Project Team Contribution");
    printf(CLR_BOLD "                       PROJECT TEAM\n\n" CLR_RESET);
    printf("  " CLR_BLUE "*" CLR_RESET " Seratun Nabi Sakib (251-15-410)\n");
    printf("  " CLR_MAGENTA "*" CLR_RESET " Karimonnessa Aney (252-15-475)\n");
    printf("  " CLR_YELLOW "*" CLR_RESET " Any Rahman (252-15-471)\n");
    printf("  " CLR_GREEN "*" CLR_RESET " Arifa Rahman (252-15-201)\n");
    printf("  " CLR_RED "*" CLR_RESET " Abir Rohan (241-15-992)\n\n");
    wait_enter();
}

/* ------------------------- MEMORY CLEANUP ------------------------- */
static void free_all_resources(void) {
    free_orders_items();
    if (users) { free(users); users = NULL; }
    if (products) { free(products); products = NULL; }
    if (orders) { free(orders); orders = NULL; }
    if (reviews) { free(reviews); reviews = NULL; }
    if (coupons) { free(coupons); coupons = NULL; }
    if (cart) { free(cart); cart = NULL; }
    if (helps) { free(helps); helps = NULL; }
}