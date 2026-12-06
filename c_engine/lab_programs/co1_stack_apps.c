#include <stdio.h>
#include <ctype.h>
#include <math.h>

char stack[100];
int top = -1;

void push(char ch) {
    if (top == 99) {
        printf("Stack Overflow\n");
    } else {
        stack[++top] = ch;
    }
}

char pop(void) {
    if (top == -1) {
        return '\0';
    }
    return stack[top--];
}

// 1. String Reversal
void reverse(void) {
    char str[100];
    printf("Enter string: ");
    scanf("%99s", str);

    top = -1;
    for (int i = 0; str[i] != '\0'; i++) {
        push(str[i]);
    }

    printf("Reversed string: ");
    while (top != -1) {
        printf("%c", pop());
    }
    printf("\n");
}

// 2. Parenthesis & Delimiter Matching
void parenthesis(void) {
    char exp[100];
    int valid = 1;

    printf("Enter expression: ");
    scanf("%99s", exp);

    top = -1;
    for (int i = 0; exp[i] != '\0'; i++) {
        if (exp[i] == '(' || exp[i] == '{' || exp[i] == '[') {
            push(exp[i]);
        } else if (exp[i] == ')' || exp[i] == '}' || exp[i] == ']') {
            char ch = pop();
            if ((exp[i] == ')' && ch != '(') ||
                (exp[i] == '}' && ch != '{') ||
                (exp[i] == ']' && ch != '[')) {
                valid = 0;
                break;
            }
        }
    }

    if (top != -1) {
        valid = 0;
    }

    if (valid) {
        printf("Balanced Parentheses\n");
    } else {
        printf("Not Balanced\n");
    }
}

// 3. Infix to Postfix Conversion
int precedence(char op) {
    if (op == '^') return 3;
    if (op == '*' || op == '/') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;
}

void infixToPostfix(void) {
    char exp[100], postfix[100];
    int k = 0;

    printf("Enter infix expression: ");
    scanf("%99s", exp);

    top = -1;
    for (int i = 0; exp[i] != '\0'; i++) {
        char ch = exp[i];
        if (isalnum((unsigned char)ch)) {
            postfix[k++] = ch;
        } else if (ch == '(') {
            push(ch);
        } else if (ch == ')') {
            while (top != -1 && stack[top] != '(') {
                postfix[k++] = pop();
            }
            pop(); // remove '('
        } else {
            while (top != -1 && precedence(stack[top]) >= precedence(ch)) {
                postfix[k++] = pop();
            }
            push(ch);
        }
    }

    while (top != -1) {
        postfix[k++] = pop();
    }
    postfix[k] = '\0';
    printf("Postfix: %s\n", postfix);
}

// 4. Postfix Expression Evaluation
int intStack[100];
int intTop = -1;

void pushInt(int n) {
    intStack[++intTop] = n;
}

int popInt(void) {
    return intStack[intTop--];
}

void evaluatePostfix(void) {
    char exp[100];
    printf("Enter postfix expression (single digits): ");
    scanf("%99s", exp);

    intTop = -1;
    for (int i = 0; exp[i] != '\0'; i++) {
        if (isdigit((unsigned char)exp[i])) {
            pushInt(exp[i] - '0');
        } else {
            int b = popInt();
            int a = popInt();
            switch (exp[i]) {
                case '+': pushInt(a + b); break;
                case '-': pushInt(a - b); break;
                case '*': pushInt(a * b); break;
                case '/': pushInt(a / b); break;
                case '%': pushInt(a % b); break;
                case '^': pushInt((int)pow(a, b)); break;
            }
        }
    }
    printf("Result: %d\n", popInt());
}

int main(void) {
    int choice;
    do {
        printf("\n1. String Reversal\n2. Parenthesis Matching\n3. Infix to Postfix\n4. Evaluate Postfix\n5. Exit\nEnter choice: ");
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
            case 1: reverse(); break;
            case 2: parenthesis(); break;
            case 3: infixToPostfix(); break;
            case 4: evaluatePostfix(); break;
            case 5: printf("Exiting...\n"); break;
            default: printf("Invalid Choice\n");
        }
    } while (choice != 5);

    return 0;
}
