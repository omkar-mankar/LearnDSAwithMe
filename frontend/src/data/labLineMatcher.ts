import type { InspectorPayload, ModuleId } from '../types/trace';

export function resolveLabTopic(moduleId: ModuleId, activeOp?: string): string {
  if (moduleId === 'co1_stack_queue') {
    return activeOp === 'queue_ops' || activeOp === 'schedule'
      ? 'co1_queues_scheduling'
      : 'co1_stack_apps';
  }
  if (moduleId === 'co2_linked_list') {
    return activeOp === 'poly' ? 'co2_poly_doubly_list' : 'co2_singly_linked_list';
  }
  if (moduleId === 'co3_tree_graph') {
    return activeOp === 'graph' ? 'co3_graph' : 'co3_bst';
  }
  return activeOp === 'search' ? 'co4_search' : 'co4_sort';
}

function findLine(lines: string[], needle: string, afterLine = 1): number | undefined {
  for (let i = Math.max(0, afterLine - 1); i < lines.length; i++) {
    if (lines[i].includes(needle)) return i + 1;
  }
  return undefined;
}

export function findLabActiveLine(
  lines: string[],
  topic: string,
  t: InspectorPayload
): number | undefined {
  if (!lines.length) return undefined;
  const op = t.activeOp || '';
  const algo = t.activeAlgo || '';
  const act = t.rawAction || t.operationTag || '';
  const tag = t.operationTag || '';
  const expl = t.explanation || '';

  if (topic === 'co1_queues_scheduling') {
    if (op === 'schedule') {
      if (tag === 'ENQUEUE') return findLine(lines, 'enqueueCircular(i);');
      if (act === 'PREEMPT') return findLine(lines, 'enqueueCircular(job);');
      if (act === 'COMPLETE') return findLine(lines, 'waiting[job] = time - burst[job];');
      return findLine(lines, 'int job = dequeueCircular();');
    }
    if (algo === 'linear') {
      if (tag === 'ENQUEUE') return findLine(lines, 'linearQ[++lRear] = item;');
      if (tag === 'DEQUEUE') return findLine(lines, 'int item = linearQ[lFront++];');
      if (tag === 'OVERFLOW') return findLine(lines, 'printf("Linear Queue Overflow');
      if (tag === 'UNDERFLOW') return findLine(lines, 'printf("Linear Queue Underflow');
      return findLine(lines, 'int linearQ[MAX];');
    }
    if (tag === 'ENQUEUE' || tag === 'INSERT_FRONT' || tag === 'INSERT_REAR') {
      return findLine(lines, 'cRear = (cRear + 1) % MAX;');
    }
    if (tag === 'DEQUEUE' || tag === 'DELETE_FRONT' || tag === 'DELETE_REAR') {
      return findLine(lines, 'int item = circQ[cFront];');
    }
    return findLine(lines, 'int circQ[MAX];');
  }

  if (topic === 'co1_stack_apps') {
    if (op === 'reverse') {
      if (tag === 'PUSH') return findLine(lines, 'push(str[i]);');
      if (tag === 'POP') return findLine(lines, 'printf("%c", pop());');
      return findLine(lines, 'void reverse(void)');
    }
    if (op === 'delimiters') {
      if (tag === 'PUSH') return findLine(lines, 'push(exp[i]);');
      if (tag === 'POP') return findLine(lines, 'char ch = pop();');
      if (act === 'MISMATCH') return findLine(lines, 'valid = 0;', 45);
      if (tag === 'FOUND') return findLine(lines, 'printf("Balanced Parentheses');
      return findLine(lines, 'void parenthesis(void)');
    }
    if (op === 'infix_postfix' || op === 'postfix_eval') {
      const phase = String(t.variables?.phase || '');
      if (phase === 'EVAL' || op === 'postfix_eval') {
        if (tag === 'PUSH') return findLine(lines, "pushInt(exp[i] - '0');");
        if (tag === 'COMPARE') return findLine(lines, 'int b = popInt();');
        return findLine(lines, 'void evaluatePostfix(void)');
      }
      if (tag === 'VISIT') return findLine(lines, 'postfix[k++] = ch;');
      if (tag === 'PUSH') return findLine(lines, 'push(ch);');
      if (tag === 'POP') return findLine(lines, 'postfix[k++] = pop();');
      return findLine(lines, 'void infixToPostfix(void)');
    }
    if (tag === 'PUSH') return findLine(lines, 'stack[++top] = ch;');
    if (tag === 'POP') return findLine(lines, 'return stack[top--];');
    return findLine(lines, 'char stack[100];');
  }

  if (topic === 'co2_singly_linked_list') {
    if (act === 'INSERT_BEGIN') return findLine(lines, 'head = newNode;');
    if (act === 'INSERT_END') return findLine(lines, 'temp->next = newNode;');
    if (act === 'INSERT_POS') return findLine(lines, 'newNode->next = temp->next;');
    if (act === 'DELETE_BEGIN') return findLine(lines, 'head = head->next;');
    if (act === 'DELETE_VALUE' || act === 'DELETE_END' || act === 'DELETE_POS') return findLine(lines, 'free(curr);');
    if (act === 'SEARCH_FOUND') return findLine(lines, 'printf("Found %d at position');
    if (act === 'SEARCH_STEP') return findLine(lines, 'temp = temp->next;', 95);
    if (act === 'TRAVERSE') return findLine(lines, 'printf("%d -> ", temp->data);');
    if (act === 'TRAVERSE_STEP') return findLine(lines, 'temp = temp->next;');
    return findLine(lines, 'struct Node *head = NULL;');
  }

  if (topic === 'co2_poly_doubly_list') {
    if (algo === 'eval' || expl.includes('Term ')) return findLine(lines, 'sum += curr->coeff * pow(x, curr->exp);');
    if (expl.includes('Backward')) return findLine(lines, 'tail = tail->prev;');
    if (expl.includes('Forward')) return findLine(lines, 'curr = curr->next;', 75);
    if (tag === 'COMPARE') return findLine(lines, 'p1->coeff + p2->coeff');
    if (tag === 'POINTER_LINK') return findLine(lines, 'result = insertTerm(result, p1->coeff');
    return findLine(lines, 'struct PolyNode *addPoly');
  }

  if (topic === 'co3_bst') {
    if (act === 'DELETE_REPLACE') return findLine(lines, 'deleteDeepestBinaryTree(root, temp);');
    if (act === 'INSERT_CREATE') return findLine(lines, 'return createNode(value);');
    if (act === 'INSERT_COMPARE') {
      return expl.includes('LEFT')
        ? findLine(lines, 'root->left = insert(root->left, value);')
        : findLine(lines, 'root->right = insert(root->right, value);');
    }
    if (act === 'DELETE_CASE_0') return findLine(lines, 'free(root);', 55);
    if (act === 'DELETE_CASE_1') return findLine(lines, 'struct Node *temp = root->right;');
    if (act === 'DELETE_CASE_2') return findLine(lines, 'struct Node *succ = findMin(root->right);');
    if (act === 'DELETE_SEARCH') return findLine(lines, 'deleteNode(root->left, key);');
    if (act === 'SEARCH_FOUND') return findLine(lines, 'if (root->data == key) return 1;');
    if (act === 'SEARCH_STEP') return findLine(lines, 'if (key < root->data) return search');
    if (act === 'PREORDER_VISIT') {
      const fn = findLine(lines, 'void preorder(') || 1;
      return findLine(lines, 'printf("%d ", root->data);', fn);
    }
    if (act === 'INORDER_VISIT') {
      const fn = findLine(lines, 'void inorder(') || 1;
      return findLine(lines, 'printf("%d ", root->data);', fn);
    }
    if (act === 'POSTORDER_VISIT') {
      const fn = findLine(lines, 'void postorder(') || 1;
      return findLine(lines, 'printf("%d ", root->data);', fn);
    }
    if (act === 'LEVELORDER_VISIT') return findLine(lines, 'struct Node *curr = queue[front++];');
    return findLine(lines, 'struct Node *insert(');
  }

  if (topic === 'co3_graph') {
    if (algo === 'bfs') {
      if (tag === 'VISIT') return findLine(lines, 'int u = queue[front++];');
      if (tag === 'ENQUEUE') return findLine(lines, 'queue[rear++] = v;');
      return findLine(lines, 'void bfs(int start)');
    }
    if (algo === 'dfs') {
      if (act === 'DFS_EDGE') return findLine(lines, 'dfsHelper(v, visited);');
      if (tag === 'VISIT') return findLine(lines, 'visited[u] = 1;', 35);
      return findLine(lines, 'void dfsHelper(');
    }
    if (tag === 'RELAX') return findLine(lines, 'dist[v] = dist[u] + adjMatrix[u][v];');
    if (tag === 'COMPARE') return findLine(lines, 'dist[u] + adjMatrix[u][v] < dist[v]');
    if (tag === 'VISIT') return findLine(lines, 'visited[u] = 1;', 60);
    return findLine(lines, 'void dijkstra(int start)');
  }

  if (topic === 'co4_search') {
    if (algo === 'linear') {
      const fn = findLine(lines, 'int linearSearch(') || 1;
      if (tag === 'FOUND') return findLine(lines, 'return i;', fn);
      return findLine(lines, 'if (arr[i] == target)', fn);
    }
    if (algo === 'sentinel') {
      const fn = findLine(lines, 'int sentinelSearch(') || 1;
      if (act === 'PLACE_SENTINEL') return findLine(lines, 'arr[n - 1] = target;', fn);
      if (tag === 'FOUND') return findLine(lines, 'return i;', fn);
      return findLine(lines, 'while (arr[i] != target)', fn);
    }
    if (algo === 'binary') {
      const fn = findLine(lines, 'int binarySearch(') || 1;
      if (tag === 'FOUND') return findLine(lines, 'return mid;', fn);
      if (act === 'GO_RIGHT') return findLine(lines, 'low = mid + 1;', fn);
      if (act === 'GO_LEFT') return findLine(lines, 'high = mid - 1;', fn);
      return findLine(lines, 'int mid = (low + high) / 2;', fn);
    }
    const fn = findLine(lines, 'int fibonacciSearch(') || 1;
    if (tag === 'FOUND') return findLine(lines, 'return i;', fn);
    if (act === 'SHIFT_1') return findLine(lines, 'offset = i;', fn);
    if (act === 'SHIFT_2') return findLine(lines, 'fibM = fibM2;', fn);
    return findLine(lines, 'int i = (offset + fibM2', fn);
  }

  if (topic === 'co4_sort') {
    if (algo === 'bubble') {
      const fn = findLine(lines, 'void bubbleSort(') || 1;
      if (tag === 'SWAP') return findLine(lines, 'swap(&arr[j], &arr[j + 1]);', fn);
      return findLine(lines, 'if (arr[j] > arr[j + 1])', fn);
    }
    if (algo === 'selection') {
      const fn = findLine(lines, 'void selectionSort(') || 1;
      if (tag === 'SWAP') return findLine(lines, 'swap(&arr[pass], &arr[minIndex]);', fn);
      return findLine(lines, 'if (arr[j] < arr[minIndex])', fn);
    }
    if (algo === 'insertion') {
      const fn = findLine(lines, 'void insertionSort(') || 1;
      if (tag === 'SWAP') return findLine(lines, 'arr[j + 1] = arr[j];', fn);
      if (act === 'INSERT') return findLine(lines, 'arr[j + 1] = key;', fn);
      return findLine(lines, 'int key = arr[i];', fn);
    }
    if (algo === 'merge') {
      if (act === 'DIVIDE') return findLine(lines, 'int mid = (low + high) / 2;');
      return findLine(lines, 'if (left[i] <= right[j])');
    }
    const partFn = findLine(lines, 'int partition(') || 1;
    if (act === 'PIVOT_PLACED') return findLine(lines, 'swap(&arr[i + 1], &arr[high]);', partFn);
    if (tag === 'SWAP') return findLine(lines, 'swap(&arr[i], &arr[j]);', partFn);
    if (act === 'PIVOT') return findLine(lines, 'int pivot = arr[high];', partFn);
    return findLine(lines, 'if (arr[j] < pivot)', partFn);
  }

  return 1;
}
