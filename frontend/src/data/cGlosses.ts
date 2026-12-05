export interface CGloss {
  pattern: string;
  title: string;
  explanation: string;
}

export const C_GLOSSES: CGloss[] = [
  {
    pattern: 'malloc(',
    title: 'malloc() — Dynamic Heap Allocation',
    explanation:
      'Requests a fresh block of memory from the heap at runtime (returns a pointer address like 0x28d2a1...). Unlike arrays, nodes can be created anytime without fixed size limits.'
  },
  {
    pattern: 'free(',
    title: 'free() — Release Heap Memory',
    explanation:
      'Returns dynamically allocated memory back to the OS so your program does not leak memory after deleting a node.'
  },
  {
    pattern: '->next',
    title: '->next — Structure Pointer Dereference',
    explanation:
      'Follows a pointer to a struct and accesses its "next" pointer field (equivalent to (*node).next). Rewiring ->next changes how nodes link together in O(1) time.'
  },
  {
    pattern: '->prev',
    title: '->prev — Backward Link Pointer',
    explanation:
      'Points to the previous node in a Doubly Linked List, allowing O(1) backward traversal from tail to head.'
  },
  {
    pattern: '->left',
    title: '->left / ->right — Binary Tree Child Pointers',
    explanation:
      'In a Binary Search Tree, ->left points to the subtree with smaller keys and ->right points to the subtree with larger keys.'
  },
  {
    pattern: '% q->capacity',
    title: 'Modulo Wrap-Around ((idx + 1) % capacity)',
    explanation:
      'Wraps an array index back to 0 when it reaches capacity, turning a linear array into a Circular Queue with zero wasted slots.'
  },
  {
    pattern: '++s->top',
    title: 'Pre-increment Top (++s->top)',
    explanation:
      'Moves the stack top index up by 1 first, then writes the new value at that slot. Push takes O(1) constant time.'
  },
  {
    pattern: 'pivot',
    title: 'Quick Sort Pivot Partitioning',
    explanation:
      'Picks a reference value (pivot) and rearranges the range so everything smaller moves left and everything larger moves right.'
  },
  {
    pattern: 'fibM',
    title: 'Fibonacci Search Offset',
    explanation:
      'Splits the sorted array using consecutive Fibonacci numbers (fibM2, fibM1, fibM) instead of dividing by 2—using only addition and subtraction.'
  },
  {
    pattern: 'dist[u] + w < dist[v]',
    title: 'Dijkstra Edge Relaxation',
    explanation:
      'Checks if going through vertex u gives a shorter total path to neighbor v than the best distance known so far. If yes, updates dist[v].'
  },
  {
    pattern: 'clock()',
    title: '<time.h> clock() CPU Timer',
    explanation:
      'Reads the C runtime processor clock ticks before and after an algorithm executes, measuring real CPU time.'
  }
];

export function findGlossesInLine(line: string): CGloss[] {
  return C_GLOSSES.filter((g) => line.includes(g.pattern));
}
