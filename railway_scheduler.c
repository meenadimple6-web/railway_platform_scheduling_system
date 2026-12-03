#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_PLATFORMS 3

typedef struct Train {
    int trainNo;
    char trainName[50];
    int priority; // 1: VIP/Emergency, 2: Superfast, 3: Normal Passenger
    struct Train* next;
} Train;

typedef struct Platform {
    int platformNo;
    int isOccupied; // 0 = Free, 1 = Occupied
    Train* currentTrain;
} Platform;

Train* pqFront = NULL;
Train* normalFront = NULL;
Train* normalRear = NULL;
Platform platforms[MAX_PLATFORMS];

void printBanner() {
    printf("\n+----------------------------------------------------------+\n");
    printf("|       INDIAN RAILWAY PLATFORM SCHEDULING SYSTEM          |\n");
    printf("|         DSA Project: Queue & Priority Queue (C)          |\n");
    printf("+----------------------------------------------------------+\n");
}

const char* getPriorityLabel(int prio) {
    switch (prio) {
        case 1: return "P1 - VIP / EMERGENCY";
        case 2: return "P2 - SUPERFAST";
        default: return "P3 - NORMAL";
    }
}

void initPlatforms() {
    for (int i = 0; i < MAX_PLATFORMS; i++) {
        platforms[i].platformNo = i + 1;
        platforms[i].isOccupied = 0;
        platforms[i].currentTrain = NULL;
    }
}
void getCurrentTime(char* buffer, size_t size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

void writeLog(const char* eventType, int trainNo, const char* trainName, int priority, int platformNo) {
    FILE *fp = fopen("station_log.txt", "a");
    if (fp == NULL) {
        printf("\n[!] Warning: Could not open station_log.txt for writing.\n");
        return;
    }

    char timeStr[30];
    getCurrentTime(timeStr, sizeof(timeStr));

    if (platformNo > 0) {
        fprintf(fp, "[%s] %-16s | Train: %-6d | Name: %-20s | %-20s | Platform: %d\n",
                timeStr, eventType, trainNo, trainName, getPriorityLabel(priority), platformNo);
    } else {
        fprintf(fp, "[%s] %-16s | Train: %-6d | Name: %-20s | %-20s | Waiting Queue\n",
                timeStr, eventType, trainNo, trainName, getPriorityLabel(priority));
    }

    fclose(fp);
}

Train* createTrain(int no, char* name, int prio) {
    Train* newTrain = (Train*)malloc(sizeof(Train));
    if (newTrain == NULL) {
        printf("\n[!] Memory allocation failed!\n");
        exit(1);
    }
    newTrain->trainNo = no;
    strcpy(newTrain->trainName, name);
    newTrain->priority = prio;
    newTrain->next = NULL;
    return newTrain;
}
void enqueuePriority(Train* newTrain) {
    if (pqFront == NULL || newTrain->priority < pqFront->priority) {
        newTrain->next = pqFront;
        pqFront = newTrain;
    } else {
        Train* temp = pqFront;
        while (temp->next != NULL && temp->next->priority <= newTrain->priority) {
            temp = temp->next;
        }
        newTrain->next = temp->next;
        temp->next = newTrain;
    }
    printf("\n[+] Queued in PRIORITY Queue : #%d %s (%s)\n",
           newTrain->trainNo, newTrain->trainName, getPriorityLabel(newTrain->priority));
    writeLog("QUEUED_PRIORITY", newTrain->trainNo, newTrain->trainName, newTrain->priority, 0);
}

void enqueueNormal(Train* newTrain) {
    if (normalRear == NULL) {
        normalFront = normalRear = newTrain;
    } else {
        normalRear->next = newTrain;
        normalRear = newTrain;
    }
    printf("\n[+] Queued in NORMAL Queue   : #%d %s (%s)\n",
           newTrain->trainNo, newTrain->trainName, getPriorityLabel(newTrain->priority));
    writeLog("QUEUED_NORMAL", newTrain->trainNo, newTrain->trainName, newTrain->priority, 0);
}

void allocatePlatforms() {
    for (int i = 0; i < MAX_PLATFORMS; i++) {
        if (platforms[i].isOccupied == 0) {
            Train* nextTrain = NULL;

            if (pqFront != NULL) {
                nextTrain = pqFront;
                pqFront = pqFront->next;
                nextTrain->next = NULL;
            } else if (normalFront != NULL) {
                nextTrain = normalFront;
                normalFront = normalFront->next;
                if (normalFront == NULL) normalRear = NULL;
                nextTrain->next = NULL;
            }

            if (nextTrain != NULL) {
                platforms[i].isOccupied = 1;
                platforms[i].currentTrain = nextTrain;
                printf("\n>>> PLATFORM %d ALLOTTED -> Train #%d (%s) [%s] <<<\n",
                       platforms[i].platformNo, nextTrain->trainNo,
                       nextTrain->trainName, getPriorityLabel(nextTrain->priority));
                writeLog("ALLOTTED", nextTrain->trainNo, nextTrain->trainName,
                         nextTrain->priority, platforms[i].platformNo);
            }
        }
    }
}
void trainArrival() {
    int no, prio;
    char name[50];

    printf("\n+---------------- TRAIN ARRIVAL ----------------+\n");
    printf("  Train Number        : ");
    if (scanf("%d", &no) != 1) {
        printf("  [!] Invalid train number!\n");
        while (getchar() != '\n');
        return;
    }

    printf("  Train Name (use _ ) : ");
    scanf("%49s", name);

    printf("  Priority Level:\n");
    printf("    1. VIP / Rajdhani / Emergency\n");
    printf("    2. Superfast Express\n");
    printf("    3. Normal Passenger / Goods\n");
    printf("  Enter Priority (1-3): ");
    if (scanf("%d", &prio) != 1 || prio < 1 || prio > 3) {
        prio = 3;
        while (getchar() != '\n');
    }
    printf("+-----------------------------------------------+\n");

    Train* t = createTrain(no, name, prio);
    if (prio == 1 || prio == 2) {
        enqueuePriority(t);
    } else {
        enqueueNormal(t);
    }

    allocatePlatforms();
}

void trainDeparture() {
    int pNo;
    printf("\n+--------------- TRAIN DEPARTURE ---------------+\n");
    printf("  Platform No (1-%d)    : ", MAX_PLATFORMS);
    if (scanf("%d", &pNo) != 1 || pNo < 1 || pNo > MAX_PLATFORMS) {
        printf("  [!] Invalid platform number!\n");
        while (getchar() != '\n');
        return;
    }
    printf("+-----------------------------------------------+\n");

    int idx = pNo - 1;
    if (platforms[idx].isOccupied == 0) {
        printf("\n[i] Platform %d is already FREE.\n", pNo);
    } else {
        Train* departing = platforms[idx].currentTrain;
        printf("\n<<< DEPARTED FROM PLATFORM %d -> Train #%d (%s) >>>\n",
               pNo, departing->trainNo, departing->trainName);
        writeLog("DEPARTED", departing->trainNo, departing->trainName, departing->priority, pNo);
        free(departing);
        platforms[idx].isOccupied = 0;
        platforms[idx].currentTrain = NULL;

        allocatePlatforms();
    }
}

void displayStatus() {
    printf("\n============================================================\n");
    printf("                  LIVE STATION DASHBOARD                    \n");
    printf("============================================================\n");

    for (int i = 0; i < MAX_PLATFORMS; i++) {
        if (platforms[i].isOccupied) {
            printf("  Platform %d : [OCCUPIED]  #%d %-18s (%s)\n",
                   platforms[i].platformNo,
                   platforms[i].currentTrain->trainNo,
                   platforms[i].currentTrain->trainName,
                   getPriorityLabel(platforms[i].currentTrain->priority));
        } else {
            printf("  Platform %d : [FREE]\n", platforms[i].platformNo);
        }
    }

    printf("\n------------------------------------------------------------\n");
    printf("  PRIORITY WAITING QUEUE (VIP / Superfast)\n");
    printf("------------------------------------------------------------\n");
    Train* temp = pqFront;
    if (!temp) {
        printf("  (No trains waiting in Priority Queue)\n");
    } else {
        while (temp != NULL) {
            printf("   -> #%d %-18s [%s]\n", temp->trainNo, temp->trainName, getPriorityLabel(temp->priority));
            temp = temp->next;
        }
    }

    printf("\n------------------------------------------------------------\n");
    printf("  NORMAL WAITING QUEUE (FIFO - Passenger / Goods)\n");
    printf("------------------------------------------------------------\n");
    temp = normalFront;
    if (!temp) {
        printf("  (No trains waiting in Normal Queue)\n");
    } else {
        while (temp != NULL) {
            printf("   -> #%d %-18s [%s]\n", temp->trainNo, temp->trainName, getPriorityLabel(temp->priority));
            temp = temp->next;
        }
    }
    printf("============================================================\n");
}

void viewLogs() {
    FILE *fp = fopen("station_log.txt", "r");
    char line[256];

    printf("\n============================================================\n");
    printf("                    STATION EVENT LOGS                      \n");
    printf("============================================================\n");
    if (fp == NULL) {
        printf("  No log records found yet.\n");
        printf("============================================================\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        printf("  %s", line);
    }

    fclose(fp);
    printf("============================================================\n");
}
int main() {
    int choice;
    initPlatforms();
    printBanner();

    while (1) {
        printf("\n+--------------------- MAIN MENU ---------------------+\n");
        printf("|  1. Train Arrival                                   |\n");
        printf("|  2. Train Departure                                 |\n");
        printf("|  3. View Live Station Status                        |\n");
        printf("|  4. View Station Logs                               |\n");
        printf("|  5. Exit                                            |\n");
        printf("+-----------------------------------------------------+\n");
        printf("  Enter Choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("  [!] Please enter a valid number!\n");
            while (getchar() != '\n');
            continue;
        }

        switch (choice) {
            case 1: trainArrival(); break;
            case 2: trainDeparture(); break;
            case 3: displayStatus(); break;
            case 4: viewLogs(); break;
            case 5:
                printf("\nExiting Railway Platform Scheduling System. Goodbye!\n");
                exit(0);
            default:
                printf("  [!] Invalid choice! Select between 1 and 5.\n");
        }
    }
    return 0;
}