/******************************************************************************

Welcome to GDB Online.
  GDB online is an online compiler and debugger tool for C, C++, Python, PHP, Ruby, 
  C#, OCaml, VB, Perl, Swift, Prolog, Javascript, Pascal, COBOL, HTML, CSS, JS
  Code, Compile, Run and Debug online from anywhere in world.

*******************************************************************************/
/*
 * Canteen Order and Billing
 * ---------------------------------------------------------------
 * - Reads the menu from a file (menu.txt)
 * - Takes an order of many items with quantity
 * - Adds GST and prints the bill with a token number
 * - End of day: shows total sales
 * - Level up: shows the top 3 selling items (using sorting)
 *
 * menu.txt format (one item per line):  id,name,price
 * Example:
 *   1,Veg Biryani,80
 *   2,Samosa,15
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ITEMS 50
#define NAME_LEN  50
#define GST_RATE  5.0f          /* GST percentage */
#define MENU_FILE "menu.txt"

typedef struct {
    int   id;
    char  name[NAME_LEN];
    float price;
    int   qtySold;              /* total quantity sold today */
    float amount;               /* bill amount (before GST) from this item today */
    float gstAmt;               /* GST amount from this item today */
    float revenue;              /* total (bill amount + GST) from this item today */
} Item;

Item menu[MAX_ITEMS];
int  itemCount   = 0;
int  tokenNumber = 0;           /* last token issued */
int  orderCount  = 0;
float totalSales = 0.0f;        /* grand total including GST */
float totalGST   = 0.0f;        /* total GST collected today */
int   totalQty   = 0;           /* total quantity sold today */

/* ---------- helpers ---------- */

void clearInput(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

/* Creates a default menu file if none exists */
void createDefaultMenu(void) {
    FILE *fp = fopen(MENU_FILE, "w");
    if (fp == NULL) {
        printf("Error: could not create %s\n", MENU_FILE);
        return;
    }
    fprintf(fp, "1,Veg Biryani,80\n");
    fprintf(fp, "2,Chicken Biryani,120\n");
    fprintf(fp, "3,Masala Dosa,50\n");
    fprintf(fp, "4,Idli (2 pcs),30\n");
    fprintf(fp, "5,Samosa,15\n");
    fprintf(fp, "6,Veg Puff,20\n");
    fprintf(fp, "7,Tea,10\n");
    fprintf(fp, "8,Coffee,15\n");
    fprintf(fp, "9,Cold Drink,25\n");
    fprintf(fp, "10,Fried Rice,70\n");
    fclose(fp);
    printf("Default %s created.\n", MENU_FILE);
}

/* Loads the menu from the file */
int loadMenu(void) {
    FILE *fp = fopen(MENU_FILE, "r");
    if (fp == NULL) {
        createDefaultMenu();
        fp = fopen(MENU_FILE, "r");
        if (fp == NULL) return 0;
    }

    itemCount = 0;
    while (itemCount < MAX_ITEMS &&
           fscanf(fp, "%d,%49[^,],%f", &menu[itemCount].id,
                  menu[itemCount].name, &menu[itemCount].price) == 3) {
        menu[itemCount].qtySold = 0;
        menu[itemCount].amount  = 0.0f;
        menu[itemCount].gstAmt  = 0.0f;
        menu[itemCount].revenue = 0.0f;
        itemCount++;
    }
    fclose(fp);
    return itemCount;
}

void showMenu(void) {
    int i;
    printf("\n=============== CANTEEN MENU ===============\n");
    printf("%-5s %-28s %10s\n", "ID", "Item", "Price (Rs)");
    printf("--------------------------------------------\n");
    for (i = 0; i < itemCount; i++) {
        printf("%-5d %-28s %10.2f\n", menu[i].id, menu[i].name, menu[i].price);
    }
    printf("============================================\n");
}

/* Returns index of item with given id, or -1 */
int findItem(int id) {
    int i;
    for (i = 0; i < itemCount; i++) {
        if (menu[i].id == id) return i;
    }
    return -1;
}

/* ---------- order & billing ---------- */

void takeOrder(void) {
    int   orderIdx[MAX_ITEMS];      /* menu index of each ordered line */
    int   orderQty[MAX_ITEMS];      /* quantity of each ordered line   */
    int   lines = 0;
    int   id, qty, idx, i;
    float subtotal = 0.0f, gst, grandTotal;

    showMenu();
    printf("\nEnter item ID and quantity. Enter 0 as ID to finish the order.\n");

    while (1) {
        printf("Item ID  : ");
        if (scanf("%d", &id) != 1) {
            printf("Invalid input! Please enter a number.\n");
            clearInput();
            continue;
        }
        if (id == 0) break;

        idx = findItem(id);
        if (idx == -1) {
            printf("Item ID %d not found in menu. Try again.\n", id);
            continue;
        }

        printf("Quantity : ");
        if (scanf("%d", &qty) != 1 || qty <= 0) {
            printf("Invalid quantity! Item not added.\n");
            clearInput();
            continue;
        }

        /* if item already ordered, just increase its quantity */
        int found = 0;
        for (i = 0; i < lines; i++) {
            if (orderIdx[i] == idx) {
                orderQty[i] += qty;
                found = 1;
                break;
            }
        }
        if (!found) {
            orderIdx[lines] = idx;
            orderQty[lines] = qty;
            lines++;
        }
        printf("Added: %d x %s\n", qty, menu[idx].name);
    }

    if (lines == 0) {
        printf("\nNo items ordered. Order cancelled.\n");
        return;
    }

    /* calculate totals */
    for (i = 0; i < lines; i++) {
        subtotal += menu[orderIdx[i]].price * orderQty[i];
    }
    gst        = subtotal * GST_RATE / 100.0f;
    grandTotal = subtotal + gst;

    /* issue token & update sales records */
    tokenNumber++;
    orderCount++;
    totalSales += grandTotal;
    totalGST   += gst;

    for (i = 0; i < lines; i++) {
        int   m    = orderIdx[i];
        float cost = menu[m].price * orderQty[i];
        menu[m].qtySold += orderQty[i];
        menu[m].amount  += cost;
        menu[m].gstAmt  += cost * GST_RATE / 100.0f;
        menu[m].revenue += cost + cost * GST_RATE / 100.0f;   /* incl. GST */
        totalQty        += orderQty[i];
    }

    /* print the bill */
    int billQty = 0;
    for (i = 0; i < lines; i++) billQty += orderQty[i];

    printf("\n============================================================\n");
    printf("                       CANTEEN BILL\n");
    printf("============================================================\n");
    printf("Token Number : %03d\n", tokenNumber);
    printf("------------------------------------------------------------\n");
    printf("%-16s %4s %8s %9s %8s %10s\n",
           "Item", "Qty", "Price", "Amount", "GST", "Total");
    printf("------------------------------------------------------------\n");
    for (i = 0; i < lines; i++) {
        int   m      = orderIdx[i];
        float amount = menu[m].price * orderQty[i];
        float lineGst = amount * GST_RATE / 100.0f;
        printf("%-16s %4d %8.2f %9.2f %8.2f %10.2f\n", menu[m].name, orderQty[i],
               menu[m].price, amount, lineGst, amount + lineGst);
    }
    printf("------------------------------------------------------------\n");
    printf("%-16s %4d\n", "Total Quantity:", billQty);
    printf("%-50s %9.2f\n", "Bill Amount (before GST):", subtotal);
    printf("GST Amount (%.1f%%)%-33s %9.2f\n", GST_RATE, ":", gst);
    printf("------------------------------------------------------------\n");
    printf("%-50s %9.2f\n", "FINAL BILL AMOUNT (incl. GST):", grandTotal);
    printf("============================================================\n");
    printf("   Your Token No: %03d  -  Thank you! Visit again\n", tokenNumber);
    printf("============================================================\n");
}

/* ---------- end of day report ---------- */

void endOfDayReport(void) {
    int order[MAX_ITEMS];
    int i, j, temp, top;

    printf("\n================================================================\n");
    printf("                    END OF DAY SALES REPORT\n");
    printf("================================================================\n");
    printf("Total orders (tokens issued) : %d\n", orderCount);
    printf("Total quantity sold          : %d\n", totalQty);
    printf("Total bill amount (excl. GST): Rs %.2f\n", totalSales - totalGST);
    printf("Total GST collected          : Rs %.2f\n", totalGST);
    printf("Total sales (incl. GST)      : Rs %.2f\n", totalSales);

    /* Level up: sort item indices by quantity sold (descending) */
    for (i = 0; i < itemCount; i++) order[i] = i;

    for (i = 0; i < itemCount - 1; i++) {
        for (j = 0; j < itemCount - i - 1; j++) {
            if (menu[order[j]].qtySold < menu[order[j + 1]].qtySold) {
                temp         = order[j];
                order[j]     = order[j + 1];
                order[j + 1] = temp;
            }
        }
    }

    printf("\n%s TOP 3 SELLING ITEMS %s\n", "-----------------------", "----------------------");
    printf("%-5s %-18s %5s %10s %9s %10s\n",
           "Rank", "Item", "Qty", "Bill Amt", "GST", "Total");
    printf("----------------------------------------------------------------\n");

    top = 0;
    for (i = 0; i < itemCount && top < 3; i++) {
        if (menu[order[i]].qtySold > 0) {
            printf("%-5d %-18s %5d %10.2f %9.2f %10.2f\n", top + 1,
                   menu[order[i]].name, menu[order[i]].qtySold,
                   menu[order[i]].amount, menu[order[i]].gstAmt,
                   menu[order[i]].revenue);
            top++;
        }
    }
    if (top == 0) {
        printf("No sales were made today.\n");
    }
    printf("================================================================\n");
}

/* ---------- main ---------- */

int main(void) {
    int choice;

    if (loadMenu() == 0) {
        printf("Could not load the menu. Exiting.\n");
        return 1;
    }

    do {
        printf("\n******* CANTEEN ORDER AND BILLING *******\n");
        printf("1. Show Menu\n");
        printf("2. Take New Order\n");
        printf("3. End of Day Report (Total Sales + Top 3 Items)\n");
        printf("4. Exit\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input! Please enter a number.\n");
            clearInput();
            choice = 0;
            continue;
        }

        switch (choice) {
            case 1: showMenu();        break;
            case 2: takeOrder();       break;
            case 3: endOfDayReport();  break;
            case 4: printf("Goodbye!\n"); break;
            default: printf("Invalid choice! Try again.\n");
        }
    } while (choice != 4);

    return 0;
}
