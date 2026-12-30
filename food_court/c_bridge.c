/*
 * Adapter for Flask. This includes the user's unchanged project.c so the API
 * uses its Order struct, pending/completed lists, addToEnd and removeOrder.
 */
#define main food_court_original_cli_main
#include "../project.c"
#undef main

typedef struct {
    int id;
    char customer[51];
    char food[51];
    int quantity;
    int unit_price;
    int total_price;
} FCOrder;

static const char *food_names[15] = {
    "Veg Burger", "Cheese Pizza", "Masala Dosa", "Veg Sandwich",
    "French Fries", "Fried Rice", "Veg Noodles", "Paneer Roll",
    "Samosa", "Veg Momos", "Ice Cream", "Chocolate Brownie",
    "Cold Coffee", "Fresh Lime Juice", "Milkshake"
};

static const int food_prices[15] = {
    80, 150, 60, 70, 90, 120, 110, 100, 20, 80, 50, 90, 60, 40, 100
};

int fc_create_order(const char *customer, int food_id, int quantity) {
    Order *order;
    if (customer == NULL || food_id < 1 || food_id > 15 ||
        quantity < 1 || quantity > 10000 ||
        quantity > 2147483647 / food_prices[food_id - 1]) return 0;

    order = (Order *)malloc(sizeof(Order));
    if (order == NULL) return 0;

    order->id = nextId++;
    strncpy(order->customer, customer, 50);
    order->customer[50] = '\0';
    strncpy(order->food, food_names[food_id - 1], 50);
    order->food[50] = '\0';
    order->quantity = quantity;
    order->unitPrice = food_prices[food_id - 1];
    order->totalPrice = quantity * order->unitPrice;
    addToEnd(&pending, order);
    return order->id;
}

int fc_count(int completed_list) {
    int count = 0;
    Order *current = completed_list ? completed : pending;
    while (current != NULL) { ++count; current = current->next; }
    return count;
}

int fc_get_order(int completed_list, int index, FCOrder *output) {
    int current_index = 0;
    Order *current = completed_list ? completed : pending;
    if (output == NULL || index < 0) return 0;
    while (current != NULL && current_index < index) {
        current = current->next;
        ++current_index;
    }
    if (current == NULL) return 0;
    output->id = current->id;
    strncpy(output->customer, current->customer, 50);
    output->customer[50] = '\0';
    strncpy(output->food, current->food, 50);
    output->food[50] = '\0';
    output->quantity = current->quantity;
    output->unit_price = current->unitPrice;
    output->total_price = current->totalPrice;
    return 1;
}

int fc_complete(int id) {
    Order *order = NULL;
    if (!removeOrder(&pending, id, &order)) return 0;
    addToEnd(&completed, order);
    return 1;
}

int fc_delete(int id) {
    Order *order = NULL;
    if (!removeOrder(&pending, id, &order)) return 0;
    free(order);
    return 1;
}

int fc_next_id(void) { return nextId; }

static void print_hex(const char *text) {
    const unsigned char *p = (const unsigned char *)text;
    while (*p) { printf("%02x", *p); ++p; }
}

static int from_hex_digit(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

static int decode_hex(const char *hex, char *output, int capacity) {
    int length = (int)strlen(hex);
    int i;
    if ((length & 1) || length / 2 >= capacity) return 0;
    for (i = 0; i < length; i += 2) {
        int high = from_hex_digit(hex[i]);
        int low = from_hex_digit(hex[i + 1]);
        if (high < 0 || low < 0) return 0;
        output[i / 2] = (char)((high << 4) | low);
    }
    output[length / 2] = '\0';
    return 1;
}

int main(void) {
    char line[256];
    setvbuf(stdout, NULL, _IONBF, 0);
    while (fgets(line, sizeof(line), stdin) != NULL) {
        char command;
        if (sscanf(line, " %c", &command) != 1) continue;
        if (command == 'A') {
            int food_id, quantity, id;
            char customer_hex[101], customer[51];
            if (sscanf(line, " %c %d %d %100s", &command, &food_id, &quantity, customer_hex) != 4 ||
                !decode_hex(customer_hex, customer, sizeof(customer))) {
                puts("0");
                continue;
            }
            id = fc_create_order(customer, food_id, quantity);
            printf("%d\n", id);
        } else if (command == 'L') {
            int completed_list = 0, i, count;
            sscanf(line, " %c %d", &command, &completed_list);
            count = fc_count(completed_list != 0);
            puts("BEGIN");
            for (i = 0; i < count; ++i) {
                FCOrder item;
                if (fc_get_order(completed_list != 0, i, &item)) {
                    printf("O\t%d\t", item.id);
                    print_hex(item.customer);
                    printf("\t");
                    print_hex(item.food);
                    printf("\t%d\t%d\t%d\n", item.quantity, item.unit_price, item.total_price);
                }
            }
            puts("END");
        } else if (command == 'M') {
            int id = 0;
            sscanf(line, " %c %d", &command, &id);
            printf("%d\n", fc_complete(id));
        } else if (command == 'D') {
            int id = 0;
            sscanf(line, " %c %d", &command, &id);
            printf("%d\n", fc_delete(id));
        } else if (command == 'N') {
            printf("%d\n", fc_next_id());
        } else {
            puts("0");
        }
    }
    freeList(pending);
    freeList(completed);
    return 0;
}
