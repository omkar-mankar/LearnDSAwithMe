@echo off
setlocal
cd /d "%~dp0"
if not exist bin mkdir bin

echo Compiling CO1: Stacks and Queues...
gcc -O2 -std=c11 -Wall -Wextra common.c co1_stack_queue.c -o bin\co1_stack_queue.exe -lm
if errorlevel 1 exit /b 1

echo Compiling CO2: Linked Lists and Polynomials...
gcc -O2 -std=c11 -Wall -Wextra common.c co2_linked_list.c -o bin\co2_linked_list.exe -lm
if errorlevel 1 exit /b 1

echo Compiling CO3: Trees and Graphs...
gcc -O2 -std=c11 -Wall -Wextra common.c co3_tree_graph.c -o bin\co3_tree_graph.exe -lm
if errorlevel 1 exit /b 1

echo Compiling CO4: Searching, Sorting and Benchmark...
gcc -O2 -std=c11 -Wall -Wextra common.c co4_search_sort.c -o bin\co4_search_sort.exe -lm
if errorlevel 1 exit /b 1

echo Compiling Unified DSA Engine (main.c)...
gcc -O2 -std=c11 -Wall -Wextra -DNO_MAIN common.c co1_stack_queue.c co2_linked_list.c co3_tree_graph.c co4_search_sort.c main.c -o bin\dsa_engine.exe -lm
if errorlevel 1 exit /b 1

echo All C engine binaries built successfully in c_engine\bin\
