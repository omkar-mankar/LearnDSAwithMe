#include "common.h"
#include "co1_stack_queue.h"
#include "co2_linked_list.h"
#include "co3_tree_graph.h"
#include "co4_search_sort.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Unified DSA Engine Entry Point
 * Dispatches requests to CO1 (Stacks/Queues), CO2 (Linked Lists),
 * CO3 (Trees/Graphs), or CO4 (Searching/Sorting/Benchmark) and prints JSON trace.
 */
static void printUsage(void) {
    printf("Usage: dsa_engine --module <co1|co2|co3|co4> --op <operation> [--payload <kv> | --stdin]\n");
}

int main(int argc, char **argv) {
    const char *moduleName = cli_get_arg(argc, argv, "--module");
    const char *operation = cli_get_arg(argc, argv, "--op");

    if (moduleName == NULL || operation == NULL) {
        printUsage();
        return 1;
    }

    char *stdinBuffer = NULL;
    const char *payload = cli_get_arg(argc, argv, "--payload");
    if (cli_has_flag(argc, argv, "--stdin")) {
        stdinBuffer = read_stdin_all();
        payload = (stdinBuffer != NULL) ? stdinBuffer : "";
    } else if (payload == NULL) {
        payload = "";
    }

    JsonBuf output;
    jb_init(&output);

    if (strcmp(moduleName, "co1") == 0 || strcmp(moduleName, "co1_stack_queue") == 0) {
        if (strcmp(operation, "queue_ops") == 0) co1_run_queue_ops(payload, &output);
        else if (strcmp(operation, "schedule") == 0) co1_run_schedule(payload, &output);
        else if (strcmp(operation, "stack_ops") == 0) co1_run_stack_ops(payload, &output);
        else if (strcmp(operation, "reverse") == 0) co1_run_reverse(payload, &output);
        else if (strcmp(operation, "delimiters") == 0) co1_run_delimiters(payload, &output);
        else if (strcmp(operation, "infix_postfix") == 0) co1_run_infix_postfix(payload, &output);
        else if (strcmp(operation, "postfix_eval") == 0) co1_run_postfix_eval(payload, &output);
        else jb_append(&output, "{\"error\":\"Unknown CO1 operation\"}");
    } else if (strcmp(moduleName, "co2") == 0 || strcmp(moduleName, "co2_linked_list") == 0) {
        if (strcmp(operation, "sll") == 0) co2_run_sll(payload, &output);
        else if (strcmp(operation, "poly") == 0) co2_run_poly(payload, &output);
        else jb_append(&output, "{\"error\":\"Unknown CO2 operation\"}");
    } else if (strcmp(moduleName, "co3") == 0 || strcmp(moduleName, "co3_tree_graph") == 0) {
        if (strcmp(operation, "bst") == 0) co3_run_bst(payload, &output);
        else if (strcmp(operation, "graph") == 0) co3_run_graph(payload, &output);
        else jb_append(&output, "{\"error\":\"Unknown CO3 operation\"}");
    } else if (strcmp(moduleName, "co4") == 0 || strcmp(moduleName, "co4_search_sort") == 0) {
        if (strcmp(operation, "search") == 0) co4_run_search(payload, &output);
        else if (strcmp(operation, "sort") == 0) co4_run_sort(payload, &output);
        else if (strcmp(operation, "benchmark") == 0) co4_run_benchmark(payload, &output);
        else jb_append(&output, "{\"error\":\"Unknown CO4 operation\"}");
    } else {
        jb_append(&output, "{\"error\":\"Unknown module\"}");
    }

    printf("%s\n", output.data);
    jb_free(&output);
    free(stdinBuffer);
    return 0;
}
