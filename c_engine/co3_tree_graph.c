#include "co3_tree_graph.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * Section A: JSON Trace Logging Helpers (Separated from Core DSA Logic)
 * ========================================================================= */

static void formatAddress(const void *pointer, char *outBuf, size_t bufSize) {
    if (pointer == NULL) {
        snprintf(outBuf, bufSize, "NULL");
    } else {
        snprintf(outBuf, bufSize, "0x%llx", (unsigned long long)(uintptr_t)pointer);
    }
}

static const char *getBstTag(const char *action) {
    if (strcmp(action, "INSERT_CREATE") == 0) return "MALLOC";
    if (strcmp(action, "INSERT_COMPARE") == 0 || strcmp(action, "SEARCH_STEP") == 0 ||
        strcmp(action, "DELETE_SEARCH") == 0) return "COMPARE";
    if (strncmp(action, "DELETE_CASE", 11) == 0) return "FREE";
    if (strstr(action, "VISIT") != NULL) return "VISIT";
    if (strcmp(action, "SEARCH_FOUND") == 0) return "FOUND";
    return action;
}

static void serializeBstNodes(JsonBuf *out, const BSTNode *node, int parentId,
                              int depth, int *xCounter, int *firstItem) {
    if (node == NULL) {
        return;
    }
    serializeBstNodes(out, node->left, node->id, depth + 1, xCounter, firstItem);

    int xOrder = *xCounter;
    *xCounter = *xCounter + 1;
    if (!(*firstItem)) {
        jb_append_char(out, ',');
    }
    *firstItem = 0;

    char addr[32];
    formatAddress(node, addr, sizeof(addr));
    jb_appendf(out, "{\"id\":%d,\"data\":%d,\"addr\":", node->id, node->data);
    jb_append_json_str(out, addr);
    jb_appendf(out, ",\"leftId\":%d,\"rightId\":%d,\"parentId\":%d,\"depth\":%d,\"xOrder\":%d}",
               node->left != NULL ? node->left->id : -1,
               node->right != NULL ? node->right->id : -1,
               parentId, depth, xOrder);

    serializeBstNodes(out, node->right, node->id, depth + 1, xCounter, firstItem);
}

static void logBstStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *action,
                       const char *explanation, const BSTree *tree, int activeNodeId,
                       const int *visited, int visitedCount,
                       const char *auxName, const int *auxValues, int auxCount) {
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    int rootId = (tree->root != NULL) ? tree->root->id : -1;
    const char *helperName = (auxName != NULL) ? auxName : "Stack";

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"action\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, action);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, getBstTag(action));
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_appendf(steps, ",\"activeNodeId\":%d,\"rootId\":%d,\"mallocCount\":%d,\"freeCount\":%d",
               activeNodeId, rootId, tree->malloc_count, tree->free_count);
    jb_appendf(steps, ",\"variables\":{\"rootId\":%d,\"activeNodeId\":%d,\"visitedCount\":%d,\"auxSize\":%d,\"mallocCount\":%d,\"freeCount\":%d}",
               rootId, activeNodeId, visitedCount, auxCount, tree->malloc_count, tree->free_count);

    jb_append(steps, ",\"visitedOrder\":");
    jb_append_int_array(steps, visited, visitedCount);
    jb_append(steps, ",\"auxName\":");
    jb_append_json_str(steps, helperName);
    jb_append(steps, ",\"auxItems\":");
    jb_append_int_array(steps, auxValues, auxCount);

    jb_append(steps, ",\"nodes\":[");
    int xCounter = 0;
    int firstItem = 1;
    serializeBstNodes(steps, tree->root, -1, 0, &xCounter, &firstItem);
    jb_append(steps, "]}");
}

static const char *getGraphTag(const char *action) {
    if (strcmp(action, "RELAX_EDGE") == 0) return "RELAX";
    if (strcmp(action, "NO_RELAX") == 0) return "COMPARE";
    if (strcmp(action, "DFS_VISIT") == 0 || strcmp(action, "BFS_DEQUEUE") == 0 ||
        strcmp(action, "SELECT_MIN") == 0) return "VISIT";
    if (strcmp(action, "BFS_ENQUEUE") == 0) return "ENQUEUE";
    return action;
}

static void logGraphStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *algo,
                         const char *action, const char *explanation, int numVertices,
                         int currentVertex, const int *visited, const int *visitOrder,
                         int visitCount, const int *frontier, int frontierCount,
                         const int *distance, const int *parentNode,
                         int relaxU, int relaxV, int relaxWeight,
                         int oldDist, int newDist, int didRelax) {
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    int currentDist = -1;
    if (distance != NULL && currentVertex >= 0 && currentVertex < numVertices && distance[currentVertex] < INT_MAX / 4) {
        currentDist = distance[currentVertex];
    }

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"algo\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, algo);
    jb_append(steps, ",\"action\":");
    jb_append_json_str(steps, action);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, getGraphTag(action));
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_appendf(steps, ",\"currentVertex\":%d", currentVertex);
    jb_appendf(steps, ",\"variables\":{\"currentVertex\":%d,\"visitedCount\":%d,\"frontierSize\":%d,\"currDist\":%d}",
               currentVertex, visitCount, frontierCount, currentDist);

    jb_append(steps, ",\"visited\":");
    jb_append_int_array(steps, visited, numVertices);
    jb_append(steps, ",\"visitOrder\":");
    jb_append_int_array(steps, visitOrder, visitCount);
    jb_append(steps, ",\"frontier\":");
    jb_append_int_array(steps, frontier, frontierCount);

    jb_append(steps, ",\"distances\":[");
    for (int i = 0; i < numVertices; ++i) {
        if (i > 0) {
            jb_append_char(steps, ',');
        }
        int d = -1;
        if (distance != NULL && distance[i] < INT_MAX / 4) {
            d = distance[i];
        }
        jb_appendf(steps, "%d", d);
    }
    jb_append(steps, "],\"parents\":");
    if (parentNode != NULL) {
        jb_append_int_array(steps, parentNode, numVertices);
    } else {
        jb_append(steps, "[]");
    }

    if (relaxU >= 0 && relaxV >= 0) {
        int safeOld = (oldDist >= INT_MAX / 4) ? -1 : oldDist;
        int safeNew = (newDist >= INT_MAX / 4) ? -1 : newDist;
        jb_appendf(steps, ",\"relaxEdge\":{\"u\":%d,\"v\":%d,\"weight\":%d,\"oldDist\":%d,\"newDist\":%d,\"relaxed\":%s}",
                   relaxU, relaxV, relaxWeight, safeOld, safeNew, didRelax ? "true" : "false");
    } else {
        jb_append(steps, ",\"relaxEdge\":null");
    }
    jb_append_char(steps, '}');
}

/* =========================================================================
 * Section B: Binary Search Tree (BST) Core Functions
 * ========================================================================= */

void bst_init(BSTree *tree) {
    tree->root = NULL;
    tree->next_id = 1;
    tree->malloc_count = 0;
    tree->free_count = 0;
}

/*
 * Create a New BST Node
 * Core Idea: Allocates a tree node in heap memory and sets leftChild and rightChild to NULL.
 * Time Complexity: Best O(1) | Average O(1) | Worst O(1).
 * Real-World Analogy: Adding a blank new leaf at the end of a family tree branch.
 */
BSTNode *bst_create_node(BSTree *tree, int data) {
    BSTNode *newNode = (BSTNode *)malloc(sizeof(BSTNode));
    if (newNode == NULL) {
        return NULL;
    }
    newNode->id = tree->next_id;
    tree->next_id = tree->next_id + 1;
    newNode->data = data;
    newNode->left = NULL;
    newNode->right = NULL;
    tree->malloc_count = tree->malloc_count + 1;
    return newNode;
}

static void freeTreeNodes(BSTree *tree, BSTNode *node) {
    if (node == NULL) {
        return;
    }
    freeTreeNodes(tree, node->left);
    freeTreeNodes(tree, node->right);
    free(node);
    tree->free_count = tree->free_count + 1;
}

void bst_free_all(BSTree *tree) {
    freeTreeNodes(tree, tree->root);
    tree->root = NULL;
}

/*
 * Insert Key into Binary Search Tree
 * Core Idea: Smaller values go into the left subtree; larger values go into the right subtree.
 * Time Complexity: Best O(1) | Average O(log N) | Worst O(N).
 * Real-World Analogy: Sorting mail into smaller-left / larger-right folders until you find an empty slot.
 */
static BSTNode *insertBstNode(BSTree *tree, BSTNode *currentNode, int value, JsonBuf *steps,
                              int *stepCount, int *callStack, int depth, int shouldLog) {
    if (currentNode == NULL) {
        BSTNode *newNode = bst_create_node(tree, value);
        if (shouldLog) {
            char msg[128];
            snprintf(msg, sizeof(msg), "Reached NULL spot -> created node(%d) with malloc().", value);
            logBstStep(steps, stepCount, __LINE__, "INSERT_CREATE", msg, tree, newNode->id,
                       NULL, 0, "CallStack", callStack, depth);
        }
        return newNode;
    }

    if (depth < 64) {
        callStack[depth] = currentNode->data;
    }
    if (shouldLog) {
        char msg[128];
        if (value < currentNode->data) {
            snprintf(msg, sizeof(msg), "%d < %d -> go LEFT.", value, currentNode->data);
        } else if (value > currentNode->data) {
            snprintf(msg, sizeof(msg), "%d > %d -> go RIGHT.", value, currentNode->data);
        } else {
            snprintf(msg, sizeof(msg), "%d == %d -> duplicate value.", value, currentNode->data);
        }
        logBstStep(steps, stepCount, __LINE__, "INSERT_COMPARE", msg, tree, currentNode->id,
                   NULL, 0, "CallStack", callStack, depth + 1);
    }

    if (value < currentNode->data) {
        currentNode->left = insertBstNode(tree, currentNode->left, value, steps, stepCount, callStack, depth + 1, shouldLog);
    } else if (value > currentNode->data) {
        currentNode->right = insertBstNode(tree, currentNode->right, value, steps, stepCount, callStack, depth + 1, shouldLog);
    } else if (shouldLog) {
        char msg[128];
        snprintf(msg, sizeof(msg), "Value %d already exists in BST (skipped).", value);
        logBstStep(steps, stepCount, __LINE__, "DUPLICATE", msg, tree, currentNode->id,
                   NULL, 0, "CallStack", callStack, depth + 1);
    }
    return currentNode;
}

static BSTNode *findSmallestNode(BSTNode *node) {
    BSTNode *currentNode = node;
    while (currentNode != NULL && currentNode->left != NULL) {
        currentNode = currentNode->left;
    }
    return currentNode;
}

/*
 * Delete Key from Binary Search Tree (0, 1, and 2 Children Cases)
 * Core Idea: Handles leaf removal directly, 1-child bypass, or replaces 2-child node with inorder successor.
 * Time Complexity: Best O(log N) | Average O(log N) | Worst O(N).
 * Real-World Analogy: Promoting the next-smallest person in line when a manager with two teams leaves.
 */
static BSTNode *deleteBstNode(BSTree *tree, BSTNode *currentNode, int value, JsonBuf *steps,
                              int *stepCount, int *callStack, int depth) {
    if (currentNode == NULL) {
        char msg[128];
        snprintf(msg, sizeof(msg), "Delete %d: reached NULL (not found).", value);
        logBstStep(steps, stepCount, __LINE__, "DELETE_MISS", msg, tree, -1,
                   NULL, 0, "CallStack", callStack, depth);
        return NULL;
    }

    if (depth < 64) {
        callStack[depth] = currentNode->data;
    }
    char msg[160];

    if (value < currentNode->data) {
        snprintf(msg, sizeof(msg), "Delete %d: %d < %d -> search LEFT.", value, value, currentNode->data);
        logBstStep(steps, stepCount, __LINE__, "DELETE_SEARCH", msg, tree, currentNode->id,
                   NULL, 0, "CallStack", callStack, depth + 1);
        currentNode->left = deleteBstNode(tree, currentNode->left, value, steps, stepCount, callStack, depth + 1);
        return currentNode;
    }

    if (value > currentNode->data) {
        snprintf(msg, sizeof(msg), "Delete %d: %d > %d -> search RIGHT.", value, value, currentNode->data);
        logBstStep(steps, stepCount, __LINE__, "DELETE_SEARCH", msg, tree, currentNode->id,
                   NULL, 0, "CallStack", callStack, depth + 1);
        currentNode->right = deleteBstNode(tree, currentNode->right, value, steps, stepCount, callStack, depth + 1);
        return currentNode;
    }

    // Found the node to delete! Check the 3 deletion cases:
    if (currentNode->left == NULL && currentNode->right == NULL) {
        // Case 1: Leaf node (0 children)
        snprintf(msg, sizeof(msg), "Case 1 (0 children): freeing leaf node(%d).", value);
        logBstStep(steps, stepCount, __LINE__, "DELETE_CASE_0", msg, tree, currentNode->id,
                   NULL, 0, "CallStack", callStack, depth + 1);
        free(currentNode);
        tree->free_count = tree->free_count + 1;
        return NULL;
    }

    if (currentNode->left == NULL || currentNode->right == NULL) {
        // Case 2: One child — link parent directly to the single child
        BSTNode *onlyChild = (currentNode->left != NULL) ? currentNode->left : currentNode->right;
        snprintf(msg, sizeof(msg), "Case 2 (1 child): bypass node(%d) to child(%d) and free().",
                 value, onlyChild->data);
        logBstStep(steps, stepCount, __LINE__, "DELETE_CASE_1", msg, tree, currentNode->id,
                   NULL, 0, "CallStack", callStack, depth + 1);
        free(currentNode);
        tree->free_count = tree->free_count + 1;
        return onlyChild;
    }

    // Case 3: Two children — copy inorder successor (smallest node in right subtree)
    BSTNode *successorNode = findSmallestNode(currentNode->right);
    snprintf(msg, sizeof(msg), "Case 3 (2 children): copy inorder successor %d into node(%d) and delete %d.",
             successorNode->data, value, successorNode->data);
    logBstStep(steps, stepCount, __LINE__, "DELETE_CASE_2", msg, tree, successorNode->id,
               NULL, 0, "CallStack", callStack, depth + 1);
    currentNode->data = successorNode->data;
    currentNode->right = deleteBstNode(tree, currentNode->right, successorNode->data, steps, stepCount, callStack, depth + 1);
    return currentNode;
}

/*
 * Search Key in Binary Search Tree
 * Core Idea: Compares target with currentNode and moves left or right, cutting remaining nodes each step.
 * Time Complexity: Best O(1) | Average O(log N) | Worst O(N).
 * Real-World Analogy: Playing "Higher or Lower" to guess a secret number.
 */
static void searchBstNode(const BSTree *tree, int target, JsonBuf *steps, int *stepCount) {
    BSTNode *currentNode = tree->root;
    int path[64];
    int pathLen = 0;
    char msg[128];

    while (currentNode != NULL) {
        if (pathLen < 64) {
            path[pathLen++] = currentNode->data;
        }
        if (currentNode->data == target) {
            snprintf(msg, sizeof(msg), "Found %d at node #%d!", target, currentNode->id);
            logBstStep(steps, stepCount, __LINE__, "SEARCH_FOUND", msg, tree, currentNode->id,
                       path, pathLen, "Path", path, pathLen);
            return;
        }
        snprintf(msg, sizeof(msg), "Checking %d: target %d is %s -> go %s.",
                 currentNode->data, target,
                 target < currentNode->data ? "smaller" : "larger",
                 target < currentNode->data ? "LEFT" : "RIGHT");
        logBstStep(steps, stepCount, __LINE__, "SEARCH_STEP", msg, tree, currentNode->id,
                   path, pathLen, "Path", path, pathLen);

        if (target < currentNode->data) {
            currentNode = currentNode->left;
        } else {
            currentNode = currentNode->right;
        }
    }

    snprintf(msg, sizeof(msg), "Reached NULL: %d is not in the BST.", target);
    logBstStep(steps, stepCount, __LINE__, "SEARCH_MISS", msg, tree, -1, path, pathLen, "Path", path, pathLen);
}

/*
 * Preorder Traversal (Root -> Left -> Right)
 * Core Idea: Visits the current node first, then recursively visits left and right subtrees.
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: Reading a book's chapter title before reading its sub-sections.
 */
static void preorderTraversal(const BSTree *tree, const BSTNode *node, JsonBuf *steps,
                              int *stepCount, int *visited, int *visitCount, int *callStack, int depth) {
    if (node == NULL) {
        return;
    }
    if (depth < 64) {
        callStack[depth] = node->data;
    }
    visited[*visitCount] = node->data;
    *visitCount = *visitCount + 1;

    char msg[128];
    snprintf(msg, sizeof(msg), "Preorder (Root-Left-Right): visited %d.", node->data);
    logBstStep(steps, stepCount, __LINE__, "PREORDER_VISIT", msg, tree, node->id,
               visited, *visitCount, "CallStack", callStack, depth + 1);

    preorderTraversal(tree, node->left, steps, stepCount, visited, visitCount, callStack, depth + 1);
    preorderTraversal(tree, node->right, steps, stepCount, visited, visitCount, callStack, depth + 1);
}

/*
 * Inorder Traversal (Left -> Root -> Right)
 * Core Idea: Visits left subtree, then current node, then right subtree — producing sorted output!
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: Reading entries on a BST from leftmost smallest number to rightmost largest.
 */
static void inorderTraversal(const BSTree *tree, const BSTNode *node, JsonBuf *steps,
                             int *stepCount, int *visited, int *visitCount, int *callStack, int depth) {
    if (node == NULL) {
        return;
    }
    if (depth < 64) {
        callStack[depth] = node->data;
    }
    inorderTraversal(tree, node->left, steps, stepCount, visited, visitCount, callStack, depth + 1);

    visited[*visitCount] = node->data;
    *visitCount = *visitCount + 1;
    char msg[128];
    snprintf(msg, sizeof(msg), "Inorder (Left-Root-Right): visited %d.", node->data);
    logBstStep(steps, stepCount, __LINE__, "INORDER_VISIT", msg, tree, node->id,
               visited, *visitCount, "CallStack", callStack, depth + 1);

    inorderTraversal(tree, node->right, steps, stepCount, visited, visitCount, callStack, depth + 1);
}

/*
 * Postorder Traversal (Left -> Right -> Root)
 * Core Idea: Visits both children before visiting the parent node (used when deleting a tree).
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: Clearing all leaves and twigs before chopping down the main trunk.
 */
static void postorderTraversal(const BSTree *tree, const BSTNode *node, JsonBuf *steps,
                               int *stepCount, int *visited, int *visitCount, int *callStack, int depth) {
    if (node == NULL) {
        return;
    }
    if (depth < 64) {
        callStack[depth] = node->data;
    }
    postorderTraversal(tree, node->left, steps, stepCount, visited, visitCount, callStack, depth + 1);
    postorderTraversal(tree, node->right, steps, stepCount, visited, visitCount, callStack, depth + 1);

    visited[*visitCount] = node->data;
    *visitCount = *visitCount + 1;
    char msg[128];
    snprintf(msg, sizeof(msg), "Postorder (Left-Right-Root): visited %d.", node->data);
    logBstStep(steps, stepCount, __LINE__, "POSTORDER_VISIT", msg, tree, node->id,
               visited, *visitCount, "CallStack", callStack, depth + 1);
}

/*
 * Level Order Traversal (Breadth-First using a Queue)
 * Core Idea: Uses a Queue to visit nodes level by level from top to bottom, left to right.
 * Time Complexity: Best O(N) | Average O(N) | Worst O(N).
 * Real-World Analogy: Reading an organization chart one floor/level at a time.
 */
static void levelOrderTraversal(const BSTree *tree, JsonBuf *steps, int *stepCount) {
    if (tree->root == NULL) {
        logBstStep(steps, stepCount, __LINE__, "LEVELORDER_EMPTY", "Tree is empty.",
                   tree, -1, NULL, 0, "Queue", NULL, 0);
        return;
    }

    const BSTNode *nodeQueue[256];
    int front = 0;
    int rear = 0;
    nodeQueue[rear++] = tree->root;

    int visited[256];
    int visitCount = 0;

    while (front < rear) {
        const BSTNode *currentNode = nodeQueue[front++];
        visited[visitCount++] = currentNode->data;

        if (currentNode->left != NULL && rear < 256) {
            nodeQueue[rear++] = currentNode->left;
        }
        if (currentNode->right != NULL && rear < 256) {
            nodeQueue[rear++] = currentNode->right;
        }

        int queueValues[256];
        int queueLen = 0;
        for (int i = front; i < rear; ++i) {
            queueValues[queueLen++] = nodeQueue[i]->data;
        }

        char msg[128];
        snprintf(msg, sizeof(msg), "Level Order: dequeued and visited %d.", currentNode->data);
        logBstStep(steps, stepCount, __LINE__, "LEVELORDER_VISIT", msg, tree, currentNode->id,
                   visited, visitCount, "Queue", queueValues, queueLen);
    }
}

/*
 * Insert Node in Level-Order Binary Tree (Assignment 5A)
 * Core Idea: Uses a queue to scan level by level and attach the new node at the first empty left or right child.
 * Time Complexity: O(N) per insertion.
 * Real-World Analogy: Filling seats row by row from left to right in an auditorium.
 */
static void insertBinaryTreeNode(BSTree *tree, int value, JsonBuf *steps, int *stepCount, int shouldLog) {
    BSTNode *newNode = bst_create_node(tree, value);
    if (tree->root == NULL) {
        tree->root = newNode;
        if (shouldLog) {
            char msg[128];
            snprintf(msg, sizeof(msg), "Tree empty -> created root node(%d) via malloc().", value);
            logBstStep(steps, stepCount, __LINE__, "INSERT_CREATE", msg, tree, newNode->id,
                       NULL, 0, "Queue", NULL, 0);
        }
        return;
    }

    BSTNode *nodeQueue[256];
    int front = 0;
    int rear = 0;
    nodeQueue[rear++] = tree->root;
    while (front < rear) {
        BSTNode *curr = nodeQueue[front++];
        if (curr->left == NULL) {
            curr->left = newNode;
            if (shouldLog) {
                char msg[128];
                snprintf(msg, sizeof(msg), "Inserted %d as LEFT child of %d (first open level-order slot).",
                         value, curr->data);
                logBstStep(steps, stepCount, __LINE__, "INSERT_CREATE", msg, tree, newNode->id,
                           NULL, 0, "Queue", NULL, 0);
            }
            return;
        }
        if (rear < 256) nodeQueue[rear++] = curr->left;

        if (curr->right == NULL) {
            curr->right = newNode;
            if (shouldLog) {
                char msg[128];
                snprintf(msg, sizeof(msg), "Inserted %d as RIGHT child of %d (first open level-order slot).",
                         value, curr->data);
                logBstStep(steps, stepCount, __LINE__, "INSERT_CREATE", msg, tree, newNode->id,
                           NULL, 0, "Queue", NULL, 0);
            }
            return;
        }
        if (rear < 256) nodeQueue[rear++] = curr->right;
    }
}

/*
 * Search Key in General Binary Tree (Level-Order Scan)
 * Core Idea: Since a general Binary Tree is not ordered, scan nodes level-by-level until target is found.
 * Time Complexity: O(N).
 * Real-World Analogy: Checking every folder on a shelf until you spot the file you want.
 */
static void searchBinaryTreeNode(const BSTree *tree, int target, JsonBuf *steps, int *stepCount) {
    if (tree->root == NULL) {
        logBstStep(steps, stepCount, __LINE__, "SEARCH_MISS", "Tree is empty.", tree, -1, NULL, 0, "Path", NULL, 0);
        return;
    }
    const BSTNode *nodeQueue[256];
    int front = 0, rear = 0;
    nodeQueue[rear++] = tree->root;
    int path[256], pathLen = 0;
    char msg[128];

    while (front < rear) {
        const BSTNode *curr = nodeQueue[front++];
        if (pathLen < 256) path[pathLen++] = curr->data;
        if (curr->data == target) {
            snprintf(msg, sizeof(msg), "Found %d in Binary Tree at node #%d!", target, curr->id);
            logBstStep(steps, stepCount, __LINE__, "SEARCH_FOUND", msg, tree, curr->id,
                       path, pathLen, "Path", path, pathLen);
            return;
        }
        snprintf(msg, sizeof(msg), "Visited node(%d) != %d -> checking next level-order node.", curr->data, target);
        logBstStep(steps, stepCount, __LINE__, "SEARCH_STEP", msg, tree, curr->id,
                   path, pathLen, "Path", path, pathLen);
        if (curr->left != NULL && rear < 256) nodeQueue[rear++] = curr->left;
        if (curr->right != NULL && rear < 256) nodeQueue[rear++] = curr->right;
    }
    snprintf(msg, sizeof(msg), "%d is not present in the Binary Tree.", target);
    logBstStep(steps, stepCount, __LINE__, "SEARCH_MISS", msg, tree, -1, path, pathLen, "Path", path, pathLen);
}

/*
 * Delete Node from Binary Tree by Replacing with Deepest Rightmost Node (Assignment 5A)
 * Core Idea: Locate target node and deepest rightmost node via BFS; copy deepest value into target and free deepest.
 * Time Complexity: O(N).
 * Real-World Analogy: Moving the bottom-right box up to plug a hole, keeping the structure compact.
 */
static void deleteBinaryTreeNode(BSTree *tree, int key, JsonBuf *steps, int *stepCount) {
    char msg[160];
    if (tree->root == NULL) {
        logBstStep(steps, stepCount, __LINE__, "DELETE_MISS", "Tree is empty.", tree, -1, NULL, 0, "Queue", NULL, 0);
        return;
    }
    if (tree->root->left == NULL && tree->root->right == NULL) {
        if (tree->root->data == key) {
            snprintf(msg, sizeof(msg), "Freed sole root node(%d).", key);
            logBstStep(steps, stepCount, __LINE__, "DELETE_CASE_0", msg, tree, tree->root->id, NULL, 0, "Queue", NULL, 0);
            free(tree->root);
            tree->root = NULL;
            tree->free_count = tree->free_count + 1;
        } else {
            snprintf(msg, sizeof(msg), "%d not found in Binary Tree.", key);
            logBstStep(steps, stepCount, __LINE__, "DELETE_MISS", msg, tree, -1, NULL, 0, "Queue", NULL, 0);
        }
        return;
    }

    BSTNode *nodeQueue[256];
    BSTNode *parentQueue[256];
    int front = 0, rear = 0;
    nodeQueue[rear] = tree->root;
    parentQueue[rear] = NULL;
    rear++;

    BSTNode *keyNode = NULL;
    BSTNode *deepest = NULL;
    BSTNode *deepestParent = NULL;

    while (front < rear) {
        deepest = nodeQueue[front];
        deepestParent = parentQueue[front];
        front++;
        if (deepest->data == key && keyNode == NULL) {
            keyNode = deepest;
        }
        if (deepest->left != NULL && rear < 256) {
            nodeQueue[rear] = deepest->left;
            parentQueue[rear] = deepest;
            rear++;
        }
        if (deepest->right != NULL && rear < 256) {
            nodeQueue[rear] = deepest->right;
            parentQueue[rear] = deepest;
            rear++;
        }
    }

    if (keyNode == NULL) {
        snprintf(msg, sizeof(msg), "%d not found in Binary Tree.", key);
        logBstStep(steps, stepCount, __LINE__, "DELETE_MISS", msg, tree, -1, NULL, 0, "Queue", NULL, 0);
        return;
    }

    int deepestVal = deepest->data;
    snprintf(msg, sizeof(msg), "Replacing node(%d) with deepest rightmost node(%d) and freeing deepest node.",
             key, deepestVal);
    keyNode->data = deepestVal;
    if (deepestParent != NULL) {
        if (deepestParent->right == deepest) deepestParent->right = NULL;
        else if (deepestParent->left == deepest) deepestParent->left = NULL;
    }
    logBstStep(steps, stepCount, __LINE__, "DELETE_REPLACE", msg, tree, keyNode->id, NULL, 0, "Queue", NULL, 0);
    free(deepest);
    tree->free_count = tree->free_count + 1;
}

void co3_run_bst(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char mode[16] = "bst";
    char initStr[512] = "50,30,70,20,40,60,80";
    char opsStr[1024] = "INORDER";
    extract_kv_str(payload, "mode", mode, sizeof(mode));
    extract_kv_str(payload, "init", initStr, sizeof(initStr));
    extract_kv_str(payload, "ops", opsStr, sizeof(opsStr));
    int isBt = (strcmp(mode, "bt") == 0);

    BSTree tree;
    bst_init(&tree);
    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;
    int callStack[64];

    int initValues[64];
    int initCount = parse_int_list(initStr, initValues, 64);
    for (int i = 0; i < initCount; ++i) {
        if (isBt) {
            insertBinaryTreeNode(&tree, initValues[i], &steps, &stepCount, 0);
        } else {
            tree.root = insertBstNode(&tree, tree.root, initValues[i], &steps, &stepCount, callStack, 0, 0);
        }
    }

    logBstStep(&steps, &stepCount, __LINE__, "INIT",
               isBt ? "Built initial Level-Order Binary Tree in heap memory."
                    : "Built initial Binary Search Tree in heap memory.",
               &tree, tree.root != NULL ? tree.root->id : -1, NULL, 0, "CallStack", NULL, 0);

    int visited[256];
    int visitCount = 0;
    char *token = strtok(opsStr, ",;");
    while (token != NULL) {
        while (*token == ' ') {
            token++;
        }
        char command[32] = {0};
        int value = 0;
        sscanf(token, "%31s %d", command, &value);

        if (strcmp(command, "INSERT") == 0) {
            if (isBt) {
                insertBinaryTreeNode(&tree, value, &steps, &stepCount, 1);
            } else {
                tree.root = insertBstNode(&tree, tree.root, value, &steps, &stepCount, callStack, 0, 1);
            }
            char msg[128];
            snprintf(msg, sizeof(msg), "Finished inserting %d into %s.", value, isBt ? "Binary Tree" : "BST");
            logBstStep(&steps, &stepCount, __LINE__, "INSERT_DONE", msg, &tree, -1, NULL, 0, "CallStack", NULL, 0);
        } else if (strcmp(command, "DELETE") == 0) {
            if (isBt) {
                deleteBinaryTreeNode(&tree, value, &steps, &stepCount);
            } else {
                tree.root = deleteBstNode(&tree, tree.root, value, &steps, &stepCount, callStack, 0);
            }
            char msg[128];
            snprintf(msg, sizeof(msg), "Completed DELETE(%d) on %s.", value, isBt ? "Binary Tree" : "BST");
            logBstStep(&steps, &stepCount, __LINE__, "DELETE_DONE", msg, &tree, -1, NULL, 0, "CallStack", NULL, 0);
        } else if (strcmp(command, "SEARCH") == 0) {
            if (isBt) {
                searchBinaryTreeNode(&tree, value, &steps, &stepCount);
            } else {
                searchBstNode(&tree, value, &steps, &stepCount);
            }
        } else if (strcmp(command, "PREORDER") == 0) {
            visitCount = 0;
            preorderTraversal(&tree, tree.root, &steps, &stepCount, visited, &visitCount, callStack, 0);
        } else if (strcmp(command, "INORDER") == 0) {
            visitCount = 0;
            inorderTraversal(&tree, tree.root, &steps, &stepCount, visited, &visitCount, callStack, 0);
        } else if (strcmp(command, "POSTORDER") == 0) {
            visitCount = 0;
            postorderTraversal(&tree, tree.root, &steps, &stepCount, visited, &visitCount, callStack, 0);
        } else if (strcmp(command, "LEVELORDER") == 0) {
            levelOrderTraversal(&tree, &steps, &stepCount);
        }
        token = strtok(NULL, ",;");
    }

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co3_tree_graph\",\"op\":\"bst\"");
    jb_append(out, ",\"mode\":");
    jb_append_json_str(out, isBt ? "bt" : "bst");
    jb_appendf(out, ",\"mallocCount\":%d,\"freeCount\":%d,\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[",
               tree.malloc_count, tree.free_count, elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");

    bst_free_all(&tree);
    jb_free(&steps);
}

/* =========================================================================
 * Section C: Graph Representations & Algorithms (BFS, DFS, Dijkstra)
 * ========================================================================= */

void graph_init(Graph *graph, int numVertices, int directed) {
    if (numVertices > 0 && numVertices <= MAX_GRAPH_V) {
        graph->num_vertices = numVertices;
    } else {
        graph->num_vertices = 6;
    }
    graph->directed = directed ? 1 : 0;

    for (int i = 0; i < MAX_GRAPH_V; ++i) {
        graph->adj_list[i] = NULL;
        for (int j = 0; j < MAX_GRAPH_V; ++j) {
            graph->adj_matrix[i][j] = 0;
        }
    }
}

static void addAdjacencyNode(Graph *graph, int fromVertex, int toVertex, int weight) {
    AdjEdge *newEdge = (AdjEdge *)malloc(sizeof(AdjEdge));
    if (newEdge == NULL) {
        return;
    }
    newEdge->to = toVertex;
    newEdge->weight = weight;
    newEdge->next = graph->adj_list[fromVertex];
    graph->adj_list[fromVertex] = newEdge;
}

void graph_add_edge(Graph *graph, int fromVertex, int toVertex, int weight) {
    if (fromVertex < 0 || fromVertex >= graph->num_vertices ||
        toVertex < 0 || toVertex >= graph->num_vertices) {
        return;
    }
    if (weight <= 0) {
        weight = 1;
    }
    graph->adj_matrix[fromVertex][toVertex] = weight;
    addAdjacencyNode(graph, fromVertex, toVertex, weight);

    if (!graph->directed && fromVertex != toVertex) {
        graph->adj_matrix[toVertex][fromVertex] = weight;
        addAdjacencyNode(graph, toVertex, fromVertex, weight);
    }
}

void graph_free_all(Graph *graph) {
    for (int i = 0; i < graph->num_vertices; ++i) {
        AdjEdge *currentEdge = graph->adj_list[i];
        while (currentEdge != NULL) {
            AdjEdge *nextEdge = currentEdge->next;
            free(currentEdge);
            currentEdge = nextEdge;
        }
        graph->adj_list[i] = NULL;
    }
}

/*
 * Breadth-First Search (BFS) on Graph
 * Core Idea: Uses a Queue to explore all immediate neighbors before moving to farther vertices.
 * Time Complexity: Best O(V + E) | Average O(V + E) | Worst O(V + E).
 * Real-World Analogy: Ripples spreading outward evenly in a pond from where a stone lands.
 */
static void runBfs(const Graph *graph, int startVertex, int *visited, int *visitOrder,
                   int *visitCount, int *distance, int *parentNode, JsonBuf *steps, int *stepCount) {
    int numVertices = graph->num_vertices;
    int bfsQueue[MAX_GRAPH_V * 2];
    int front = 0;
    int rear = 0;
    char msg[192];

    visited[startVertex] = 1;
    distance[startVertex] = 0;
    bfsQueue[rear++] = startVertex;

    logGraphStep(steps, stepCount, __LINE__, "bfs", "BFS_INIT",
                 "Placed start vertex in Queue (distance = 0).",
                 numVertices, startVertex, visited, visitOrder, *visitCount,
                 bfsQueue + front, rear - front, distance, parentNode, -1, -1, 0, 0, 0, 0);

    while (front < rear) {
        int u = bfsQueue[front++];
        visitOrder[*visitCount] = u;
        *visitCount = *visitCount + 1;

        snprintf(msg, sizeof(msg), "BFS dequeued vertex V%d.", u);
        logGraphStep(steps, stepCount, __LINE__, "bfs", "BFS_DEQUEUE", msg,
                     numVertices, u, visited, visitOrder, *visitCount,
                     bfsQueue + front, rear - front, distance, parentNode, -1, -1, 0, 0, 0, 0);

        for (int v = 0; v < numVertices; ++v) {
            if (graph->adj_matrix[u][v] > 0 && !visited[v]) {
                visited[v] = 1;
                parentNode[v] = u;
                distance[v] = distance[u] + 1;
                bfsQueue[rear++] = v;

                snprintf(msg, sizeof(msg), "Discovered neighbor V%d from V%d -> enqueued.", v, u);
                logGraphStep(steps, stepCount, __LINE__, "bfs", "BFS_ENQUEUE", msg,
                             numVertices, u, visited, visitOrder, *visitCount,
                             bfsQueue + front, rear - front, distance, parentNode,
                             u, v, graph->adj_matrix[u][v], -1, distance[v], 1);
            }
        }
    }
}

/*
 * Depth-First Search (DFS) on Graph
 * Core Idea: Explores as far as possible down each branch before backtracking.
 * Time Complexity: Best O(V + E) | Average O(V + E) | Worst O(V + E).
 * Real-World Analogy: Walking through a maze by always taking the first unvisited turn until a dead end.
 */
static void runDfsRecursive(const Graph *graph, int u, int *visited, int *visitOrder,
                            int *visitCount, int *callStack, int depth, int *parentNode,
                            JsonBuf *steps, int *stepCount) {
    visited[u] = 1;
    visitOrder[*visitCount] = u;
    *visitCount = *visitCount + 1;
    if (depth < MAX_GRAPH_V) {
        callStack[depth] = u;
    }

    char msg[128];
    snprintf(msg, sizeof(msg), "DFS visited vertex V%d (depth %d).", u, depth);
    logGraphStep(steps, stepCount, __LINE__, "dfs", "DFS_VISIT", msg,
                 graph->num_vertices, u, visited, visitOrder, *visitCount,
                 callStack, depth + 1, NULL, parentNode, -1, -1, 0, 0, 0, 0);

    for (int v = 0; v < graph->num_vertices; ++v) {
        if (graph->adj_matrix[u][v] > 0 && !visited[v]) {
            parentNode[v] = u;
            snprintf(msg, sizeof(msg), "Following edge V%d -> V%d.", u, v);
            logGraphStep(steps, stepCount, __LINE__, "dfs", "DFS_EDGE", msg,
                         graph->num_vertices, u, visited, visitOrder, *visitCount,
                         callStack, depth + 1, NULL, parentNode,
                         u, v, graph->adj_matrix[u][v], 0, 0, 1);
            runDfsRecursive(graph, v, visited, visitOrder, visitCount, callStack, depth + 1, parentNode, steps, stepCount);
        }
    }
}

/*
 * Dijkstra's Shortest Path Algorithm
 * Core Idea: Repeatedly picks the closest unvisited vertex and relaxes (shortens) neighbor distances.
 * Time Complexity: Best O(V^2) | Average O(V^2) | Worst O(V^2) with adjacency scan.
 * Real-World Analogy: GPS navigation finding the shortest driving distance from home to every city.
 */
static void runDijkstra(const Graph *graph, int startVertex, int *visited, int *visitOrder,
                        int *visitCount, int *distance, int *parentNode, JsonBuf *steps, int *stepCount) {
    int numVertices = graph->num_vertices;
    distance[startVertex] = 0;

    int frontier[MAX_GRAPH_V];
    int frontierCount = 0;
    for (int i = 0; i < numVertices; ++i) {
        frontier[frontierCount++] = i;
    }
    char msg[192];

    logGraphStep(steps, stepCount, __LINE__, "dijkstra", "DIJKSTRA_INIT",
                 "Set distance[start] = 0 and all other distances = infinity.",
                 numVertices, startVertex, visited, visitOrder, *visitCount,
                 frontier, frontierCount, distance, parentNode, -1, -1, 0, 0, 0, 0);

    for (int step = 0; step < numVertices; ++step) {
        int u = -1;
        int minDistance = INT_MAX / 2;
        for (int i = 0; i < numVertices; ++i) {
            if (!visited[i] && distance[i] < minDistance) {
                minDistance = distance[i];
                u = i;
            }
        }
        if (u == -1) {
            break;
        }

        visited[u] = 1;
        visitOrder[*visitCount] = u;
        *visitCount = *visitCount + 1;

        frontierCount = 0;
        for (int i = 0; i < numVertices; ++i) {
            if (!visited[i] && distance[i] < INT_MAX / 4) {
                frontier[frontierCount++] = i;
            }
        }
        snprintf(msg, sizeof(msg), "Picked closest unvisited vertex V%d (distance = %d).", u, distance[u]);
        logGraphStep(steps, stepCount, __LINE__, "dijkstra", "SELECT_MIN", msg,
                     numVertices, u, visited, visitOrder, *visitCount,
                     frontier, frontierCount, distance, parentNode, -1, -1, 0, 0, 0, 0);

        for (AdjEdge *edge = graph->adj_list[u]; edge != NULL; edge = edge->next) {
            int v = edge->to;
            int w = edge->weight;
            if (visited[v]) {
                continue;
            }

            if (distance[u] + w < distance[v]) {
                int oldDist = distance[v];
                distance[v] = distance[u] + w;
                parentNode[v] = u;

                frontierCount = 0;
                for (int i = 0; i < numVertices; ++i) {
                    if (!visited[i] && distance[i] < INT_MAX / 4) {
                        frontier[frontierCount++] = i;
                    }
                }
                snprintf(msg, sizeof(msg), "Relaxed V%d -> V%d (weight %d): shorter distance = %d!",
                         u, v, w, distance[v]);
                logGraphStep(steps, stepCount, __LINE__, "dijkstra", "RELAX_EDGE", msg,
                             numVertices, u, visited, visitOrder, *visitCount,
                             frontier, frontierCount, distance, parentNode,
                             u, v, w, oldDist, distance[v], 1);
            } else {
                snprintf(msg, sizeof(msg), "Checked V%d -> V%d (weight %d): %d + %d is not shorter.",
                         u, v, w, distance[u], w);
                logGraphStep(steps, stepCount, __LINE__, "dijkstra", "NO_RELAX", msg,
                             numVertices, u, visited, visitOrder, *visitCount,
                             frontier, frontierCount, distance, parentNode,
                             u, v, w, distance[v], distance[u] + w, 0);
            }
        }
    }
}

void co3_run_graph(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char algo[32] = "dijkstra";
    char edgesStr[1024] = "0-1:4,0-2:2,1-2:1,1-3:5,2-3:8,2-4:10,3-4:2,3-5:6,4-5:3";
    extract_kv_str(payload, "algo", algo, sizeof(algo));
    extract_kv_str(payload, "edges", edgesStr, sizeof(edgesStr));
    int numVertices = extract_kv_int(payload, "vertices", 6);
    int directed = extract_kv_int(payload, "directed", 0);
    int startVertex = extract_kv_int(payload, "start", 0);

    if (numVertices < 2) numVertices = 2;
    if (numVertices > MAX_GRAPH_V) numVertices = MAX_GRAPH_V;
    if (startVertex < 0 || startVertex >= numVertices) startVertex = 0;

    Graph graph;
    graph_init(&graph, numVertices, directed);

    char copy[1024];
    snprintf(copy, sizeof(copy), "%s", edgesStr);
    char *token = strtok(copy, ",;");
    while (token != NULL) {
        while (*token == ' ') {
            token++;
        }
        int u = 0, v = 0, w = 1;
        if (sscanf(token, "%d-%d:%d", &u, &v, &w) >= 2) {
            graph_add_edge(&graph, u, v, w);
        }
        token = strtok(NULL, ",;");
    }

    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;

    int visited[MAX_GRAPH_V] = {0};
    int visitOrder[MAX_GRAPH_V] = {0};
    int visitCount = 0;
    int parentNode[MAX_GRAPH_V];
    int distance[MAX_GRAPH_V];
    for (int i = 0; i < numVertices; ++i) {
        parentNode[i] = -1;
        distance[i] = INT_MAX / 2;
    }

    if (strcmp(algo, "bfs") == 0) {
        runBfs(&graph, startVertex, visited, visitOrder, &visitCount, distance, parentNode, &steps, &stepCount);
    } else if (strcmp(algo, "dfs") == 0) {
        int callStack[MAX_GRAPH_V];
        logGraphStep(&steps, &stepCount, __LINE__, "dfs", "DFS_INIT",
                     "Starting Depth-First Search (DFS) from start vertex.",
                     numVertices, startVertex, visited, visitOrder, visitCount,
                     NULL, 0, NULL, parentNode, -1, -1, 0, 0, 0, 0);
        runDfsRecursive(&graph, startVertex, visited, visitOrder, &visitCount, callStack, 0, parentNode, &steps, &stepCount);
    } else {
        strcpy(algo, "dijkstra");
        runDijkstra(&graph, startVertex, visited, visitOrder, &visitCount, distance, parentNode, &steps, &stepCount);
    }

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co3_tree_graph\",\"op\":\"graph\",\"algo\":");
    jb_append_json_str(out, algo);
    jb_appendf(out, ",\"vertices\":%d,\"directed\":%s,\"start\":%d,\"time_us\":%.3f,\"clock_ms\":%.4f",
               numVertices, directed ? "true" : "false", startVertex, elapsedUs, clockMs);

    jb_append(out, ",\"adjMatrix\":[");
    for (int i = 0; i < numVertices; ++i) {
        if (i > 0) jb_append_char(out, ',');
        jb_append_int_array(out, graph.adj_matrix[i], numVertices);
    }
    jb_append(out, "]");

    jb_append(out, ",\"adjList\":[");
    for (int i = 0; i < numVertices; ++i) {
        if (i > 0) jb_append_char(out, ',');
        jb_appendf(out, "{\"vertex\":%d,\"edges\":[", i);
        int firstEdge = 1;
        for (AdjEdge *e = graph.adj_list[i]; e != NULL; e = e->next) {
            if (!firstEdge) jb_append_char(out, ',');
            firstEdge = 0;
            char addr[32];
            formatAddress(e, addr, sizeof(addr));
            jb_appendf(out, "{\"to\":%d,\"weight\":%d,\"addr\":", e->to, e->weight);
            jb_append_json_str(out, addr);
            jb_append_char(out, '}');
        }
        jb_append(out, "]}");
    }
    jb_append(out, "]");

    jb_append(out, ",\"finalDistances\":[");
    for (int i = 0; i < numVertices; ++i) {
        if (i > 0) jb_append_char(out, ',');
        jb_appendf(out, "%d", (distance[i] >= INT_MAX / 4) ? -1 : distance[i]);
    }
    jb_append(out, "],\"finalParents\":");
    jb_append_int_array(out, parentNode, numVertices);

    jb_append(out, ",\"steps\":[");
    jb_append(out, steps.data);
    jb_append(out, "]}");

    graph_free_all(&graph);
    jb_free(&steps);
}

#ifndef NO_MAIN
int main(int argc, char **argv) {
    const char *op = cli_get_arg(argc, argv, "--op");
    if (op == NULL) {
        op = "bst";
    }

    char *stdinBuf = NULL;
    const char *payload = cli_get_arg(argc, argv, "--payload");
    if (cli_has_flag(argc, argv, "--stdin")) {
        stdinBuf = read_stdin_all();
        payload = (stdinBuf != NULL) ? stdinBuf : "";
    } else if (payload == NULL) {
        payload = "";
    }

    JsonBuf out;
    jb_init(&out);

    if (strcmp(op, "bst") == 0) {
        co3_run_bst(payload, &out);
    } else if (strcmp(op, "graph") == 0) {
        co3_run_graph(payload, &out);
    } else {
        jb_append(&out, "{\"error\":\"Unknown op for co3_tree_graph\"}");
    }

    printf("%s\n", out.data);
    jb_free(&out);
    free(stdinBuf);
    return 0;
}
#endif
