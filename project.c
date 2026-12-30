#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Order {
    int id;
    char customer[51];
    char food[51];
    int quantity;
    int unitPrice;
    int totalPrice;
    struct Order *next;
} Order;

Order *pending = NULL;
Order *completed = NULL;
int nextId = 1001;

// Add order at the end of linked list
void addToEnd(Order **head, Order *order) {
    order->next = NULL;

    if (*head == NULL) {
        *head = order;
        return;
    }

    Order *current = *head;

    while (current->next != NULL)
        current = current->next;

    current->next = order;
}

// Display food menu
void displayMenu() {
    printf("\n============== FOOD MENU ==============\n");
    printf("1.  Veg Burger          - Rs.80\n");
    printf("2.  Cheese Pizza        - Rs.150\n");
    printf("3.  Masala Dosa         - Rs.60\n");
    printf("4.  Veg Sandwich        - Rs.70\n");
    printf("5.  French Fries        - Rs.90\n");
    printf("6.  Fried Rice          - Rs.120\n");
    printf("7.  Veg Noodles         - Rs.110\n");
    printf("8.  Paneer Roll         - Rs.100\n");
    printf("9.  Samosa              - Rs.20\n");
    printf("10. Veg Momos           - Rs.80\n");
    printf("11. Ice Cream           - Rs.50\n");
    printf("12. Chocolate Brownie   - Rs.90\n");
    printf("13. Cold Coffee         - Rs.60\n");
    printf("14. Fresh Lime Juice    - Rs.40\n");
    printf("15. Milkshake           - Rs.100\n");
    printf("=======================================\n");
}

// Add new order
void addOrder() {
    Order *order = (Order *)malloc(sizeof(Order));
    int choice;

    if (order == NULL) {
        printf("Memory allocation failed!\n");
        return;
    }

    order->id = nextId++;

    printf("\nEnter customer name: ");
    scanf(" %50[^\n]", order->customer);

    displayMenu();

    printf("\nSelect food item (1-15): ");
    scanf("%d", &choice);

    switch (choice) {
        case 1:
            strcpy(order->food, "Veg Burger");
            order->unitPrice = 80;
            break;

        case 2:
            strcpy(order->food, "Cheese Pizza");
            order->unitPrice = 150;
            break;

        case 3:
            strcpy(order->food, "Masala Dosa");
            order->unitPrice = 60;
            break;

        case 4:
            strcpy(order->food, "Veg Sandwich");
            order->unitPrice = 70;
            break;

        case 5:
            strcpy(order->food, "French Fries");
            order->unitPrice = 90;
            break;

        case 6:
            strcpy(order->food, "Fried Rice");
            order->unitPrice = 120;
            break;

        case 7:
            strcpy(order->food, "Veg Noodles");
            order->unitPrice = 110;
            break;

        case 8:
            strcpy(order->food, "Paneer Roll");
            order->unitPrice = 100;
            break;

        case 9:
            strcpy(order->food, "Samosa");
            order->unitPrice = 20;
            break;

        case 10:
            strcpy(order->food, "Veg Momos");
            order->unitPrice = 80;
            break;

        case 11:
            strcpy(order->food, "Ice Cream");
            order->unitPrice = 50;
            break;

        case 12:
            strcpy(order->food, "Chocolate Brownie");
            order->unitPrice = 90;
            break;

        case 13:
            strcpy(order->food, "Cold Coffee");
            order->unitPrice = 60;
            break;

        case 14:
            strcpy(order->food, "Fresh Lime Juice");
            order->unitPrice = 40;
            break;

        case 15:
            strcpy(order->food, "Milkshake");
            order->unitPrice = 100;
            break;

        default:
            printf("Invalid food choice!\n");
            free(order);
            return;
    }

    printf("Enter quantity: ");
    scanf("%d", &order->quantity);

    if (order->quantity <= 0 ||
        order->quantity > 10000 ||
        order->quantity > 2147483647 / order->unitPrice) {
        printf("Invalid quantity!\n");
        free(order);
        return;
    }

    order->totalPrice = order->quantity * order->unitPrice;

    addToEnd(&pending, order);

    printf("\n========== ORDER BILL ==========\n");
    printf("Order ID   : %d\n", order->id);
    printf("Customer   : %s\n", order->customer);
    printf("Food       : %s\n", order->food);
    printf("Unit Price : Rs.%d\n", order->unitPrice);
    printf("Quantity   : %d\n", order->quantity);
    printf("--------------------------------\n");
    printf("Total Bill : Rs.%d\n", order->totalPrice);
    printf("================================\n");

    printf("Order placed successfully!\n");
}

// Display orders
void displayOrders(Order *head) {
    if (head == NULL) {
        printf("No orders available.\n");
        return;
    }

    printf("\nID\tCustomer\tFood\t\tQty\tPrice\tTotal\n");

    while (head != NULL) {
        printf("%d\t%s\t\t%s\t%d\t%d\t%d\n",
               head->id,
               head->customer,
               head->food,
               head->quantity,
               head->unitPrice,
               head->totalPrice);

        head = head->next;
    }
}

// Search order
void searchOrder() {
    int id;
    Order *temp;

    printf("Enter Order ID: ");
    scanf("%d", &id);

    temp = pending;

    while (temp != NULL) {
        if (temp->id == id) {
            printf("\nOrder Found - PENDING\n");
            printf("Customer: %s\n", temp->customer);
            printf("Food: %s\n", temp->food);
            printf("Quantity: %d\n", temp->quantity);
            printf("Total Price: Rs.%d\n", temp->totalPrice);
            return;
        }

        temp = temp->next;
    }

    temp = completed;

    while (temp != NULL) {
        if (temp->id == id) {
            printf("\nOrder Found - COMPLETED\n");
            printf("Customer: %s\n", temp->customer);
            printf("Food: %s\n", temp->food);
            printf("Quantity: %d\n", temp->quantity);
            printf("Total Price: Rs.%d\n", temp->totalPrice);
            return;
        }

        temp = temp->next;
    }

    printf("Order not found!\n");
}

// Remove order from linked list
int removeOrder(Order **head, int id, Order **removed) {
    Order *current = *head;
    Order *previous = NULL;

    while (current != NULL && current->id != id) {
        previous = current;
        current = current->next;
    }

    if (current == NULL)
        return 0;

    if (previous == NULL)
        *head = current->next;
    else
        previous->next = current->next;

    *removed = current;
    return 1;
}

// Complete order
void completeOrder() {
    int id;
    Order *order = NULL;

    printf("Enter Order ID: ");
    scanf("%d", &id);

    if (removeOrder(&pending, id, &order)) {
        addToEnd(&completed, order);
        printf("Order completed successfully!\n");
    } else {
        printf("Pending order not found!\n");
    }
}

// Delete order
void deleteOrder() {
    int id;
    Order *order = NULL;

    printf("Enter Order ID: ");
    scanf("%d", &id);

    if (removeOrder(&pending, id, &order)) {
        free(order);
        printf("Order deleted successfully!\n");
    } else {
        printf("Pending order not found!\n");
    }
}

// Free allocated memory
void freeList(Order *head) {
    while (head != NULL) {
        Order *temp = head;
        head = head->next;
        free(temp);
    }
}

// Main function
int main() {
    int choice;

    do {
        printf("\n====================================\n");
        printf("     FOOD COURT ORDER MANAGEMENT\n");
        printf("====================================\n");

        printf("1. Add New Order\n");
        printf("2. Display Pending Orders\n");
        printf("3. Display Completed Orders\n");
        printf("4. Search Order\n");
        printf("5. Complete Order\n");
        printf("6. Delete Order\n");
        printf("7. Display Food Menu\n");
        printf("8. Exit\n");

        printf("\nEnter your choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                addOrder();
                break;

            case 2:
                printf("\n========== PENDING ORDERS ==========\n");
                displayOrders(pending);
                break;

            case 3:
                printf("\n========= COMPLETED ORDERS =========\n");
                displayOrders(completed);
                break;

            case 4:
                searchOrder();
                break;

            case 5:
                completeOrder();
                break;

            case 6:
                deleteOrder();
                break;

            case 7:
                displayMenu();
                break;

            case 8:
                printf("\nThank you for using Food Court Management System!\n");
                break;

            default:
                printf("Invalid choice! Please try again.\n");
        }

    } while (choice != 8);

    freeList(pending);
    freeList(completed);

    return 0;
}

