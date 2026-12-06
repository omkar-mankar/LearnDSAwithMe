#include <stdio.h>
#include <stdlib.h>

struct Node {
    int data;
    struct Node *left;
    struct Node *right;
};

struct Node *createNode(int value) {
    struct Node *newNode = (struct Node *)malloc(sizeof(struct Node));
    newNode->data = value;
    newNode->left = NULL;
    newNode->right = NULL;
    return newNode;
}

// 1. Insert Node in BST
struct Node *insert(struct Node *root, int value) {
    if (root == NULL) {
        return createNode(value);
    }
    if (value < root->data) {
        root->left = insert(root->left, value);
    } else if (value > root->data) {
        root->right = insert(root->right, value);
    }
    return root;
}

// 2. Search Node in BST
int search(struct Node *root, int key) {
    if (root == NULL) return 0;
    if (root->data == key) return 1;
    if (key < root->data) return search(root->left, key);
    return search(root->right, key);
}

// 3. Delete Node (0, 1, and 2 Children Cases)
struct Node *findMin(struct Node *root) {
    while (root->left != NULL) {
        root = root->left;
    }
    return root;
}

struct Node *deleteNode(struct Node *root, int key) {
    if (root == NULL) return NULL;

    if (key < root->data) {
        root->left = deleteNode(root->left, key);
    } else if (key > root->data) {
        root->right = deleteNode(root->right, key);
    } else {
        // Case 1: Leaf node (0 children)
        if (root->left == NULL && root->right == NULL) {
            free(root);
            return NULL;
        }
        // Case 2: 1 child
        if (root->left == NULL) {
            struct Node *temp = root->right;
            free(root);
            return temp;
        }
        if (root->right == NULL) {
            struct Node *temp = root->left;
            free(root);
            return temp;
        }
        // Case 3: 2 children (replace with inorder successor)
        struct Node *succ = findMin(root->right);
        root->data = succ->data;
        root->right = deleteNode(root->right, succ->data);
    }
    return root;
}

// 4. All 4 Tree Traversals
void preorder(struct Node *root) {
    if (root == NULL) return;
    printf("%d ", root->data);
    preorder(root->left);
    preorder(root->right);
}

void inorder(struct Node *root) {
    if (root == NULL) return;
    inorder(root->left);
    printf("%d ", root->data);
    inorder(root->right);
}

void postorder(struct Node *root) {
    if (root == NULL) return;
    postorder(root->left);
    postorder(root->right);
    printf("%d ", root->data);
}

void levelOrder(struct Node *root) {
    if (root == NULL) return;
    struct Node *queue[100];
    int front = 0, rear = 0;
    queue[rear++] = root;

    while (front < rear) {
        struct Node *curr = queue[front++];
        printf("%d ", curr->data);
        if (curr->left != NULL) queue[rear++] = curr->left;
        if (curr->right != NULL) queue[rear++] = curr->right;
    }
}

int main(void) {
    struct Node *root = NULL;
    int values[] = {50, 30, 70, 20, 40, 60, 80};
    for (int i = 0; i < 7; i++) {
        root = insert(root, values[i]);
    }

    printf("Inorder    : "); inorder(root); printf("\n");
    printf("Preorder   : "); preorder(root); printf("\n");
    printf("Postorder  : "); postorder(root); printf("\n");
    printf("LevelOrder : "); levelOrder(root); printf("\n");

    root = deleteNode(root, 50);
    printf("After Delete 50 (Inorder): "); inorder(root); printf("\n");

    return 0;
}

/* 5. General Binary Tree (Level-Order Insert & Deepest-Replace Delete - Assignment 5A) */
struct Node *insertBinaryTree(struct Node *root, int val) {
    struct Node *newNode = createNode(val);
    if (root == NULL) return newNode;
    struct Node *queue[100];
    int front = 0, rear = 0;
    queue[rear++] = root;
    while (front < rear) {
        struct Node *temp = queue[front++];
        if (temp->left == NULL) { temp->left = newNode; return root; }
        queue[rear++] = temp->left;
        if (temp->right == NULL) { temp->right = newNode; return root; }
        queue[rear++] = temp->right;
    }
    return root;
}

void deleteDeepestBinaryTree(struct Node *root, struct Node *deepNode) {
    struct Node *queue[100];
    int front = 0, rear = 0;
    queue[rear++] = root;
    while (front < rear) {
        struct Node *temp = queue[front++];
        if (temp->right) {
            if (temp->right == deepNode) { temp->right = NULL; free(deepNode); return; }
            queue[rear++] = temp->right;
        }
        if (temp->left) {
            if (temp->left == deepNode) { temp->left = NULL; free(deepNode); return; }
            queue[rear++] = temp->left;
        }
    }
}

struct Node *deleteBinaryTree(struct Node *root, int key) {
    if (root == NULL) return NULL;
    if (root->left == NULL && root->right == NULL) {
        if (root->data == key) { free(root); return NULL; }
        return root;
    }
    struct Node *queue[100];
    int front = 0, rear = 0;
    queue[rear++] = root;
    struct Node *keyNode = NULL, *temp = NULL;
    while (front < rear) {
        temp = queue[front++];
        if (temp->data == key) keyNode = temp;
        if (temp->left) queue[rear++] = temp->left;
        if (temp->right) queue[rear++] = temp->right;
    }
    if (keyNode != NULL) {
        int x = temp->data;
        deleteDeepestBinaryTree(root, temp);
        keyNode->data = x;
    }
    return root;
}
