#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <time.h>

#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS 0x20
#endif

/* Shared memory variables */
int *BankAccount;
sem_t *mutex;

/* Function prototypes */
void dear_old_dad();
void lovable_mom();
void poor_student(int id);

/* Setup shared memory and semaphore */
void setup_shared_memory() {
    BankAccount = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                       MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    *BankAccount = 0; // initial bank balance

    mutex = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE,
                 MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    sem_init(mutex, 1, 1); // shared semaphore initialized to 1
}

/* Dear Old Dad Process */
void dear_old_dad() {
    int localBalance;
    while (1) {
        sleep(rand() % 6); // sleep 0–5 seconds
        printf("Dear Old Dad: Attempting to Check Balance\n");

        sem_wait(mutex);
        localBalance = *BankAccount;
        int r = rand() % 2;

        if (r == 0) {
            if (localBalance < 100) {
                int amount = rand() % 100 + 1;
                localBalance += amount;
                printf("Dear Old Dad: Deposits $%d / Balance = $%d\n", amount, localBalance);
                *BankAccount = localBalance;
            } else {
                printf("Dear Old Dad: Thinks Student has enough Cash ($%d)\n", localBalance);
            }
        } else {
            printf("Dear Old Dad: Last Checking Balance = $%d\n", localBalance);
        }
        sem_post(mutex);
    }
}

/* Poor Student Process */
void poor_student(int id) {
    int localBalance;
    while (1) {
        sleep(rand() % 6); // sleep 0–5 seconds
        printf("Poor Student %d: Attempting to Check Balance\n", id);

        sem_wait(mutex);
        localBalance = *BankAccount;
        int r = rand() % 2;

        if (r == 0) {
            int need = rand() % 50 + 1;
            printf("Poor Student %d needs $%d\n", id, need);
            if (need <= localBalance) {
                localBalance -= need;
                printf("Poor Student %d: Withdraws $%d / Balance = $%d\n", id, need, localBalance);
                *BankAccount = localBalance;
            } else {
                printf("Poor Student %d: Not Enough Cash ($%d)\n", id, localBalance);
            }
        } else {
            printf("Poor Student %d: Last Checking Balance = $%d\n", id, localBalance);
        }
        sem_post(mutex);
    }
}

/* Lovable Mom Process */
void lovable_mom() {
    int localBalance;
    while (1) {
        sleep(rand() % 11); // sleep 0–10 seconds
        printf("Lovable Mom: Attempting to Check Balance\n");

        sem_wait(mutex);
        localBalance = *BankAccount;

        if (localBalance <= 100) {
            int amount = rand() % 125 + 1;
            localBalance += amount;
            printf("Lovable Mom: Deposits $%d / Balance = $%d\n", amount, localBalance);
            *BankAccount = localBalance;
        } else {
            printf("Lovable Mom: Thinks Student has enough Cash ($%d)\n", localBalance);
        }
        sem_post(mutex);
    }
}

/* Main Function */
int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <num_parents> <num_students>\n", argv[0]);
        exit(1);
    }

    int num_parents = atoi(argv[1]);
    int num_students = atoi(argv[2]);

    setup_shared_memory();
    srand(time(NULL));

    printf("Starting simulation with %d parent(s) and %d student(s)\n",
           num_parents, num_students);

    // Fork parents
    for (int i = 0; i < num_parents; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            if (i == 0)
                dear_old_dad();
            else
                lovable_mom();
            exit(0);
        }
    }

    // Fork students
    for (int i = 0; i < num_students; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            poor_student(i + 1);
            exit(0);
        }
    }

    // Parent process waits (until manually stopped)
    for (int i = 0; i < num_parents + num_students; i++) {
        wait(NULL);
    }

    sem_destroy(mutex);
    munmap(BankAccount, sizeof(int));
    munmap(mutex, sizeof(sem_t));

    return 0;
}
