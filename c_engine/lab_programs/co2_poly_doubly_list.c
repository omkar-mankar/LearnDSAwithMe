#include <stdio.h>
#include <stdlib.h>
#include <math.h>

struct PolyNode {
    int coeff;
    int exp;
    struct PolyNode *prev;
    struct PolyNode *next;
};

struct PolyNode *insertTerm(struct PolyNode *head, int coeff, int exp) {
    if (coeff == 0) return head;

    struct PolyNode *newNode = (struct PolyNode *)malloc(sizeof(struct PolyNode));
    newNode->coeff = coeff;
    newNode->exp = exp;
    newNode->prev = NULL;
    newNode->next = NULL;

    if (head == NULL) {
        return newNode;
    }

    struct PolyNode *curr = head;
    while (curr->next != NULL) {
        curr = curr->next;
    }
    curr->next = newNode;
    newNode->prev = curr;
    return head;
}

// Add Two Polynomials
struct PolyNode *addPoly(struct PolyNode *p1, struct PolyNode *p2) {
    struct PolyNode *result = NULL;
    while (p1 != NULL && p2 != NULL) {
        if (p1->exp > p2->exp) {
            result = insertTerm(result, p1->coeff, p1->exp);
            p1 = p1->next;
        } else if (p2->exp > p1->exp) {
            result = insertTerm(result, p2->coeff, p2->exp);
            p2 = p2->next;
        } else {
            result = insertTerm(result, p1->coeff + p2->coeff, p1->exp);
            p1 = p1->next;
            p2 = p2->next;
        }
    }
    while (p1 != NULL) {
        result = insertTerm(result, p1->coeff, p1->exp);
        p1 = p1->next;
    }
    while (p2 != NULL) {
        result = insertTerm(result, p2->coeff, p2->exp);
        p2 = p2->next;
    }
    return result;
}

// Evaluate Polynomial at x
double evaluatePoly(struct PolyNode *head, double x) {
    double sum = 0;
    struct PolyNode *curr = head;
    while (curr != NULL) {
        sum += curr->coeff * pow(x, curr->exp);
        curr = curr->next;
    }
    return sum;
}

// Forward & Backward Traversal
void displayForward(struct PolyNode *head) {
    struct PolyNode *curr = head;
    while (curr != NULL) {
        printf("%dx^%d ", curr->coeff, curr->exp);
        if (curr->next != NULL) printf("+ ");
        curr = curr->next;
    }
    printf("\n");
}

void displayBackward(struct PolyNode *head) {
    if (head == NULL) return;
    struct PolyNode *tail = head;
    while (tail->next != NULL) {
        tail = tail->next;
    }
    while (tail != NULL) {
        printf("%dx^%d ", tail->coeff, tail->exp);
        if (tail->prev != NULL) printf("<- ");
        tail = tail->prev;
    }
    printf("\n");
}

int main(void) {
    struct PolyNode *p1 = NULL;
    struct PolyNode *p2 = NULL;

    // Example: P1 = 3x^2 + 2x + 5, P2 = 1x^2 - 2x + 4
    p1 = insertTerm(p1, 3, 2);
    p1 = insertTerm(p1, 2, 1);
    p1 = insertTerm(p1, 5, 0);

    p2 = insertTerm(p2, 1, 2);
    p2 = insertTerm(p2, -2, 1);
    p2 = insertTerm(p2, 4, 0);

    printf("P1 Forward : "); displayForward(p1);
    printf("P1 Backward: "); displayBackward(p1);

    struct PolyNode *sum = addPoly(p1, p2);
    printf("P1 + P2    : "); displayForward(sum);
    printf("P1(2)      = %.2f\n", evaluatePoly(p1, 2.0));

    return 0;
}
