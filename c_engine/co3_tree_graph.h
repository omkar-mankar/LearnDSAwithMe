#ifndef CO3_TREE_GRAPH_H
#define CO3_TREE_GRAPH_H

#include "common.h"

#define MAX_GRAPH_V 16

/* Binary Search Tree Node */
typedef struct BSTNode {
    int id;
    int data;
    struct BSTNode *left;
    struct BSTNode *right;
} BSTNode;

typedef struct {
    BSTNode *root;
    int next_id;
    int malloc_count;
    int free_count;
} BSTree;

/* Adjacency List Edge Node */
typedef struct AdjEdge {
    int to;
    int weight;
    struct AdjEdge *next;
} AdjEdge;

typedef struct {
    int num_vertices;
    int directed;
    int adj_matrix[MAX_GRAPH_V][MAX_GRAPH_V];
    AdjEdge *adj_list[MAX_GRAPH_V];
} Graph;

/* BST Core Functions */
void bst_init(BSTree *tree);
void bst_free_all(BSTree *tree);
BSTNode *bst_create_node(BSTree *tree, int data);

/* Graph Core Functions */
void graph_init(Graph *g, int n, int directed);
void graph_add_edge(Graph *g, int u, int v, int weight);
void graph_free_all(Graph *g);

/* Module Runners producing JSON trace */
void co3_run_bst(const char *payload, JsonBuf *out);
void co3_run_graph(const char *payload, JsonBuf *out);

#endif /* CO3_TREE_GRAPH_H */
