#include <stdio.h>

#define MAX 10

/* 1. Linear Queue */
int linearQ[MAX];
int lFront = -1, lRear = -1;

void enqueueLinear(int item) {
    if (lRear == MAX - 1) {
        printf("Linear Queue Overflow\n");
        return;
    }
    if (lFront == -1) {
        lFront = 0;
    }
    linearQ[++lRear] = item;
    printf("Enqueued %d at rear = %d\n", item, lRear);
}

int dequeueLinear(void) {
    if (lFront == -1 || lFront > lRear) {
        printf("Linear Queue Underflow\n");
        return -1;
    }
    int item = linearQ[lFront++];
    if (lFront > lRear) {
        lFront = -1;
        lRear = -1;
    }
    return item;
}

/* 2. Circular Queue */
int circQ[MAX];
int cFront = -1, cRear = -1, cCount = 0;

void enqueueCircular(int item) {
    if (cCount == MAX) {
        printf("Circular Queue Full\n");
        return;
    }
    if (cFront == -1) {
        cFront = 0;
    }
    cRear = (cRear + 1) % MAX;
    circQ[cRear] = item;
    cCount++;
    printf("Circular Enqueued %d at rear = %d\n", item, cRear);
}

int dequeueCircular(void) {
    if (cCount == 0) {
        printf("Circular Queue Empty\n");
        return -1;
    }
    int item = circQ[cFront];
    cCount--;
    if (cCount == 0) {
        cFront = -1;
        cRear = -1;
    } else {
        cFront = (cFront + 1) % MAX;
    }
    return item;
}

/* 3. Round Robin CPU Scheduling using Circular Queue */
void roundRobinDemo(void) {
    int n = 4, quantum = 2;
    int burst[4] = {8, 2, 1, 2};
    int remaining[4] = {8, 2, 1, 2};
    int waiting[4] = {0};
    int time = 0, completed = 0;

    cFront = -1; cRear = -1; cCount = 0;
    for (int i = 0; i < n; i++) {
        enqueueCircular(i);
    }

    while (completed < n) {
        int job = dequeueCircular();
        int slice = (remaining[job] < quantum) ? remaining[job] : quantum;
        time += slice;
        remaining[job] -= slice;

        printf("P%d ran for %d units (t = %d)\n", job + 1, slice, time);

        if (remaining[job] > 0) {
            enqueueCircular(job);
        } else {
            waiting[job] = time - burst[job];
            completed++;
        }
    }

    float totalWait = 0;
    for (int i = 0; i < n; i++) {
        totalWait += waiting[i];
    }
    printf("Average Waiting Time = %.2f\n", totalWait / n);
}

/* 4. Deque Scheduling (Shorter Burst at Front, Longer Burst at Rear - Assignment 1) */
void dequeScheduleDemo(void) {
    int n = 3;
    int burst[3] = {6, 2, 4};
    int dq[MAX], dqBt[MAX];
    int front = -1, rear = -1;

    for (int i = 0; i < n; i++) {
        if (front == -1) {
            front = rear = 0;
            dq[front] = i + 1; dqBt[front] = burst[i];
        } else if (burst[i] <= dqBt[front]) {
            front = (front - 1 + MAX) % MAX;
            dq[front] = i + 1; dqBt[front] = burst[i];
        } else {
            rear = (rear + 1) % MAX;
            dq[rear] = i + 1; dqBt[rear] = burst[i];
        }
    }

    int time = 0;
    while (front != -1) {
        int id = dq[front], bt = dqBt[front];
        time += bt;
        printf("Deque Executed J%d | CT=%d | TAT=%d | WT=%d\n", id, time, time, time - bt);
        if (front == rear) front = rear = -1;
        else front = (front + 1) % MAX;
    }
}

/* 5. Priority Queue (Shortest Job First - Assignment 1) */
void prioritySjfDemo(void) {
    int n = 3;
    int pqId[3] = {1, 2, 3}, pqBt[3] = {6, 2, 4};
    int time = 0, rem = n;
    while (rem > 0) {
        int minIdx = 0;
        for (int i = 1; i < rem; i++) {
            if (pqBt[i] < pqBt[minIdx]) minIdx = i;
        }
        int id = pqId[minIdx], bt = pqBt[minIdx];
        time += bt;
        printf("SJF Executed J%d | CT=%d | TAT=%d | WT=%d\n", id, time, time, time - bt);
        for (int i = minIdx; i < rem - 1; i++) {
            pqId[i] = pqId[i + 1];
            pqBt[i] = pqBt[i + 1];
        }
        rem--;
    }
}

int main(void) {
    int choice, value;
    do {
        printf("\n1. Linear Enqueue\n2. Linear Dequeue\n3. Circular Enqueue\n4. Circular Dequeue\n5. Round Robin Demo\n6. Deque (Shorter Front / Longer Rear)\n7. Priority Queue (SJF)\n8. Exit\nEnter choice: ");
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
            case 1:
                printf("Enter value: ");
                scanf("%d", &value);
                enqueueLinear(value);
                break;
            case 2:
                value = dequeueLinear();
                if (value != -1) printf("Dequeued: %d\n", value);
                break;
            case 3:
                printf("Enter value: ");
                scanf("%d", &value);
                enqueueCircular(value);
                break;
            case 4:
                value = dequeueCircular();
                if (value != -1) printf("Dequeued: %d\n", value);
                break;
            case 5:
                roundRobinDemo();
                break;
            case 6:
                dequeScheduleDemo();
                break;
            case 7:
                prioritySjfDemo();
                break;
            case 8:
                printf("Exiting...\n");
                break;
            default:
                printf("Invalid Choice\n");
        }
    } while (choice != 8);

    return 0;
}
