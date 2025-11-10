#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <time.h>
#include <sys/wait.h>

void DearOldDad(int *BankAccount, sem_t *mutex);
void PoorStudent(int *BankAccount, sem_t *mutex, int student_id);
void LovableMom(int *BankAccount, sem_t *mutex);

int main(int argc, char **argv)
{
    int fd, zero = 0, *BankAccount;
    sem_t *mutex;
    int num_parents, num_students;
    pid_t pid;

    if (argc != 3) {
        printf("Usage: %s <num_parents> <num_students>\n", argv[0]);
        printf("num_parents: 1 (Dad only) or 2 (Dad and Mom)\n");
        exit(1);
    }

    num_parents = atoi(argv[1]);
    num_students = atoi(argv[2]);

    if (num_parents < 1 || num_parents > 2) {
        printf("num_parents must be 1 or 2\n");
        exit(1);
    }

    if (num_students < 1) {
        printf("num_students must be at least 1\n");
        exit(1);
    }

    fd = open("account.txt", O_RDWR | O_CREAT | O_TRUNC, S_IRWXU);
    write(fd, &zero, sizeof(int));
    BankAccount = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);

    if ((mutex = sem_open("/bankaccount_sem", O_CREAT, 0644, 1)) == SEM_FAILED) {
        perror("semaphore initialization");
        exit(1);
    }

    srand(time(NULL));

    for (int i = 0; i < num_students; i++) {
        pid = fork();
        if (pid == 0) {
            srand(time(NULL) ^ (getpid() << 16));
            PoorStudent(BankAccount, mutex, i + 1);
            exit(0);
        }
    }

    pid = fork();
    if (pid == 0) {
        srand(time(NULL) ^ (getpid() << 16));
        DearOldDad(BankAccount, mutex);
        exit(0);
    }

    if (num_parents == 2) {
        pid = fork();
        if (pid == 0) {
            srand(time(NULL) ^ (getpid() << 16));
            LovableMom(BankAccount, mutex);
            exit(0);
        }
    }

    for (int i = 0; i < num_students + num_parents; i++) {
        wait(NULL);
    }

    sem_close(mutex);
    sem_unlink("/bankaccount_sem");
    munmap(BankAccount, sizeof(int));
    unlink("account.txt");

    exit(0);
}

void DearOldDad(int *BankAccount, sem_t *mutex)
{
    while (1) {
        sleep(rand() % 6);

        printf("Dear Old Dad: Attempting to Check Balance\n");

        int randomNum = rand() % 100;

        if (randomNum % 2 == 0) {
            sem_wait(mutex);
            int localBalance = *BankAccount;

            if (localBalance < 100) {
                int amount = rand() % 101;

                if (amount % 2 == 0) {
                    localBalance += amount;
                    printf("Dear old Dad: Deposits $%d / Balance = $%d\n", amount, localBalance);
                    *BankAccount = localBalance;
                } else {
                    printf("Dear old Dad: Doesn't have any money to give\n");
                }
            } else {
                printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", localBalance);
            }
            sem_post(mutex);
        } else {
            sem_wait(mutex);
            int localBalance = *BankAccount;
            printf("Dear Old Dad: Last Checking Balance = $%d\n", localBalance);
            sem_post(mutex);
        }
    }
}

void PoorStudent(int *BankAccount, sem_t *mutex, int student_id)
{
    while (1) {
        sleep(rand() % 6);

        printf("Poor Student: Attempting to Check Balance\n");

        int randomNum = rand() % 100;

        if (randomNum % 2 == 0) {
            sem_wait(mutex);
            int localBalance = *BankAccount;

            int need = rand() % 51;
            printf("Poor Student needs $%d\n", need);

            if (need <= localBalance) {
                localBalance -= need;
                printf("Poor Student: Withdraws $%d / Balance = $%d\n", need, localBalance);
                *BankAccount = localBalance;
            } else {
                printf("Poor Student: Not Enough Cash ($%d)\n", localBalance);
            }
            sem_post(mutex);
        } else {
            sem_wait(mutex);
            int localBalance = *BankAccount;
            printf("Poor Student: Last Checking Balance = $%d\n", localBalance);
            sem_post(mutex);
        }
    }
}

void LovableMom(int *BankAccount, sem_t *mutex)
{
    while (1) {
        sleep(rand() % 11);

        printf("Loveable Mom: Attempting to Check Balance\n");

        sem_wait(mutex);
        int localBalance = *BankAccount;

        if (localBalance <= 100) {
            int amount = rand() % 126;
            localBalance += amount;
            printf("Lovable Mom: Deposits $%d / Balance = $%d\n", amount, localBalance);
            *BankAccount = localBalance;
        }
        sem_post(mutex);
    }
}