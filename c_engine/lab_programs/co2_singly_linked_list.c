#include <stdio.h>
#include <stdlib.h>

struct Node {
    int data;
    struct Node *next;
};

struct Node *head = NULL;

struct Node *createNode(int value) {
    struct Node *newNode = (struct Node *)malloc(sizeof(struct Node));
    newNode->data = value;
    newNode->next = NULL;
    return newNode;
}

// 1. Insert at Beginning
void insertBegin(int value) {
    struct Node *newNode = createNode(value);
    newNode->next = head;
    head = newNode;
}

// 2. Insert at End
void insertEnd(int value) {
    struct Node *newNode = createNode(value);
    if (head == NULL) {
        head = newNode;
        return;
    }
    struct Node *temp = head;
    while (temp->next != NULL) {
        temp = temp->next;
    }
    temp->next = newNode;
}

// 3. Insert at Position (0-based)
void insertPos(int value, int pos) {
    if (pos == 0 || head == NULL) {
        insertBegin(value);
        return;
    }
    struct Node *temp = head;
    for (int i = 0; i < pos - 1 && temp->next != NULL; i++) {
        temp = temp->next;
    }
    struct Node *newNode = createNode(value);
    newNode->next = temp->next;
    temp->next = newNode;
}

// 4. Delete from Beginning
void deleteBegin(void) {
    if (head == NULL) {
        printf("List is empty\n");
        return;
    }
    struct Node *temp = head;
    head = head->next;
    free(temp);
}

// 5. Delete by Value
void deleteValue(int value) {
    struct Node *curr = head;
    struct Node *prev = NULL;

    while (curr != NULL && curr->data != value) {
        prev = curr;
        curr = curr->next;
    }
    if (curr == NULL) {
        printf("%d not found\n", value);
        return;
    }
    if (prev == NULL) {
        head = curr->next;
    } else {
        prev->next = curr->next;
    }
    free(curr);
}

// 6. Search & Display
void search(int value) {
    struct Node *temp = head;
    int pos = 1;
    while (temp != NULL) {
        if (temp->data == value) {
            printf("Found %d at position %d\n", value, pos);
            return;
        }
        temp = temp->next;
        pos++;
    }
    printf("%d not found\n", value);
}

void display(void) {
    struct Node *temp = head;
    while (temp != NULL) {
        printf("%d -> ", temp->data);
        temp = temp->next;
    }
    printf("NULL\n");
}

int main(void) {
    int choice, value, pos;
    do {
        printf("\n1. Insert Begin\n2. Insert End\n3. Insert Pos\n4. Delete Begin\n5. Delete Value\n6. Search\n7. Display\n8. Exit\nEnter choice: ");
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
            case 1: printf("Value: "); scanf("%d", &value); insertBegin(value); break;
            case 2: printf("Value: "); scanf("%d", &value); insertEnd(value); break;
            case 3: printf("Value & Pos: "); scanf("%d %d", &value, &pos); insertPos(value, pos); break;
            case 4: deleteBegin(); break;
            case 5: printf("Value: "); scanf("%d", &value); deleteValue(value); break;
            case 6: printf("Search Value: "); scanf("%d", &value); search(value); break;
            case 7: display(); break;
            case 8: printf("Exiting...\n"); break;
            default: printf("Invalid Choice\n");
        }
    } while (choice != 8);

    return 0;
}
