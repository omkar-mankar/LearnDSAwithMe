CC = gcc
CFLAGS = -O2 -std=c11 -Wall -Wextra -I.
LDFLAGS = -lm

BIN_DIR = bin

all: $(BIN_DIR)/co1_stack_queue $(BIN_DIR)/co2_linked_list $(BIN_DIR)/co3_tree_graph $(BIN_DIR)/co4_search_sort $(BIN_DIR)/dsa_engine

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/co1_stack_queue: common.c co1_stack_queue.c common.h co1_stack_queue.h | $(BIN_DIR)
	$(CC) $(CFLAGS) common.c co1_stack_queue.c -o $@ $(LDFLAGS)

$(BIN_DIR)/co2_linked_list: common.c co2_linked_list.c common.h co2_linked_list.h | $(BIN_DIR)
	$(CC) $(CFLAGS) common.c co2_linked_list.c -o $@ $(LDFLAGS)

$(BIN_DIR)/co3_tree_graph: common.c co3_tree_graph.c common.h co3_tree_graph.h | $(BIN_DIR)
	$(CC) $(CFLAGS) common.c co3_tree_graph.c -o $@ $(LDFLAGS)

$(BIN_DIR)/co4_search_sort: common.c co4_search_sort.c common.h co4_search_sort.h | $(BIN_DIR)
	$(CC) $(CFLAGS) common.c co4_search_sort.c -o $@ $(LDFLAGS)

$(BIN_DIR)/dsa_engine: common.c co1_stack_queue.c co2_linked_list.c co3_tree_graph.c co4_search_sort.c main.c | $(BIN_DIR)
	$(CC) $(CFLAGS) -DNO_MAIN common.c co1_stack_queue.c co2_linked_list.c co3_tree_graph.c co4_search_sort.c main.c -o $@ $(LDFLAGS)

clean:
	rm -rf $(BIN_DIR)

.PHONY: all clean
