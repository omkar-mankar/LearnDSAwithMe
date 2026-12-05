export interface ConceptGuide {
  title: string;
  analogy: string;
  howItWorks: string;
  complexity: string;
}

export const CONCEPTS: Record<string, ConceptGuide> = {
  schedule: {
    title: 'CPU & Job Scheduling with Queues',
    analogy: 'Like a checkout line at a store — or a round-robin turn timer in a board game.',
    howItWorks:
      'Operating systems use Queues to decide which waiting task runs next on the CPU. FCFS serves tasks in arrival order; Round Robin gives each task a small time slice; Priority Queue serves the most important task first.',
    complexity: 'Queue Enqueue / Dequeue: O(1) for Linear, Circular & Deque'
  },
  queue_ops: {
    title: 'How Queues Work (FIFO)',
    analogy: 'Think of a tunnel or ticket line: First In, First Out (FIFO).',
    howItWorks:
      'New items join at the REAR and leave from the FRONT. Circular Queues wrap around empty slots so space is never wasted, while a Deque lets you add or remove from both ends.',
    complexity: 'Time: O(1) per operation  |  Space: O(Capacity)'
  },
  stack_apps: {
    title: 'How Stacks Work (LIFO)',
    analogy: 'Like a stack of plates: the last plate placed on top is the first one you pick up.',
    howItWorks:
      'Stacks follow Last In, First Out (LIFO). That simple rule makes them ideal for reversing text, checking matching brackets, and converting math formulas into Postfix notation.',
    complexity: 'Push / Pop / Peek: O(1)  |  Expression scan: O(N)'
  },
  sll: {
    title: 'Singly Linked List & Heap Memory',
    analogy: 'Like a treasure hunt where each clue holds a value and points to the next clue’s address.',
    howItWorks:
      'Instead of storing elements side by side in an array, C allocates each node separately with malloc(). Inserting or removing at the front only changes pointers—no shifting needed!',
    complexity: 'Insert/Delete at Head: O(1)  |  Search/Insert at End: O(N)'
  },
  poly: {
    title: 'Polynomials with Doubly Linked Lists',
    analogy: 'A two-way train where each car holds a term (like 5x³) and links both forward and backward.',
    howItWorks:
      'Each node stores a coefficient, exponent, prev pointer, and next pointer. Adding two polynomials simply walks both sorted lists together and combines terms with matching exponents.',
    complexity: 'Addition & Evaluation: O(N + M)'
  },
  bst: {
    title: 'Binary Search Tree (BST)',
    analogy: 'Like a number-guessing game: smaller numbers go left, larger numbers go right.',
    howItWorks:
      'Every node splits the search space in half. Inorder traversal visits Left → Root → Right, which always prints the tree in sorted order!',
    complexity: 'Average Search / Insert / Delete: O(log N)  |  Worst: O(N)'
  },
  graph: {
    title: 'Graphs, BFS, DFS & Shortest Path',
    analogy: 'Like a city map where intersections are vertices and roads (with distances) are edges.',
    howItWorks:
      'BFS explores nearby neighbors level-by-level using a Queue. DFS dives deep down one path first. Dijkstra’s algorithm keeps updating the shortest known distance to every vertex.',
    complexity: 'BFS / DFS: O(V + E)  |  Dijkstra: O(V²)'
  },
  search: {
    title: 'Searching Algorithms',
    analogy: 'Linear search checks pages one by one; Binary search opens a dictionary right in the middle.',
    howItWorks:
      'Linear & Sentinel Search work on any list. Binary & Fibonacci Search require a sorted list, allowing them to skip half the remaining elements on every step.',
    complexity: 'Linear: O(N)  |  Binary & Fibonacci: O(log N)'
  },
  sort: {
    title: 'Sorting Algorithms Step-by-Step',
    analogy: 'Arranging playing cards in your hand (Insertion) vs splitting piles in half (Merge & Quick).',
    howItWorks:
      'Simple sorts (Bubble, Selection, Insertion) are easy to follow and work great on small lists. Merge Sort and Quick Sort divide the list recursively for massive speedups.',
    complexity: 'Bubble/Selection/Insertion: O(N²)  |  Merge/Quick: O(N log N)'
  },
  benchmark: {
    title: 'Real C Performance Benchmark Lab',
    analogy: 'Test-driving all 5 algorithms on real tracks from 100 items up to 10,000 items.',
    howItWorks:
      'Your C11 engine generates arrays in Random, Sorted, or Reverse order, runs all 5 sorting algorithms, and measures exact CPU clock() time, comparisons, and swaps.',
    complexity: 'Notice how O(N²) curves shoot up while O(N log N) stays nearly flat!'
  }
};
