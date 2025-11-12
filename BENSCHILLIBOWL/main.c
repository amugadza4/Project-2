#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>

#include "BENSCHILLIBOWL.h"

#define BENSCHILLIBOWL_SIZE 100
#define NUM_CUSTOMERS 90
#define NUM_COOKS 10
#define ORDERS_PER_CUSTOMER 3
#define EXPECTED_NUM_ORDERS NUM_CUSTOMERS * ORDERS_PER_CUSTOMER

BENSCHILLIBOWL *bcb;

/* Customer thread */
void* BENSCHILLIBOWLCustomer(void* tid) {
    int customer_id = (int)(long) tid;

    for (int i = 0; i < ORDERS_PER_CUSTOMER; i++) {
        Order* order = malloc(sizeof(Order));
        order->customer_id = customer_id;
        order->menu_item = PickRandomMenuItem();

        int order_num = AddOrder(bcb, order);
        printf("Customer %d placed order %d: %s\n",
               customer_id, order_num, order->menu_item);
    }
    return NULL;
}

/* Cook thread */
void* BENSCHILLIBOWLCook(void* tid) {
    int cook_id = (int)(long) tid;
    int orders_fulfilled = 0;

    while (1) {
        Order* order = GetOrder(bcb);
        if (!order) break;

        printf("Cook #%d fulfilled order %d for customer %d: %s\n",
               cook_id, order->order_number, order->customer_id, order->menu_item);
        free(order);
        orders_fulfilled++;
    }

    printf("Cook #%d fulfilled %d orders\n", cook_id, orders_fulfilled);
    return NULL;
}

int main() {
    bcb = OpenRestaurant(BENSCHILLIBOWL_SIZE, EXPECTED_NUM_ORDERS);

    pthread_t customer_threads[NUM_CUSTOMERS];
    pthread_t cook_threads[NUM_COOKS];

    for (int i = 0; i < NUM_CUSTOMERS; i++) {
        pthread_create(&customer_threads[i], NULL, BENSCHILLIBOWLCustomer, (void*)(long)(i+1));
    }

    for (int i = 0; i < NUM_COOKS; i++) {
        pthread_create(&cook_threads[i], NULL, BENSCHILLIBOWLCook, (void*)(long)(i+1));
    }

    for (int i = 0; i < NUM_CUSTOMERS; i++)
        pthread_join(customer_threads[i], NULL);

    for (int i = 0; i < NUM_COOKS; i++)
        pthread_join(cook_threads[i], NULL);

    CloseRestaurant(bcb);
    return 0;
}
