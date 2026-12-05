export type ModuleId =
  | 'co1_stack_queue'
  | 'co2_linked_list'
  | 'co3_tree_graph'
  | 'co4_search_sort';

export interface StepTelemetry {
  line: number;
  line_number: number;
  operation_tag: string;
  explanation: string;
  variables: Record<string, string | number>;
}

export interface InspectorPayload {
  activeOp?: string;
  activeAlgo?: string;
  rawAction?: string;
  lineNumber?: number;
  operationTag?: string;
  explanation?: string;
  variables: Record<string, string | number>;
  prevVariables?: Record<string, string | number>;
  timeUs?: number;
  clockMs?: number;
}

export interface SourceResponse {
  module: ModuleId;
  cFile: string;
  hFile: string;
  source: string;
  header: string;
  lineCount: number;
}

export interface HealthResponse {
  ok: boolean;
  platform: string;
  binaries: Record<ModuleId, boolean>;
}

/* ---------------- CO1 Types ---------------- */
export interface QueueSlot {
  value: number | null;
  priority?: number;
  occupied: boolean;
}

export interface QueueStep extends StepTelemetry {
  step: number;
  queueType: string;
  action: string;
  message: string;
  front: number;
  rear: number;
  count: number;
  capacity: number;
  highlightIndex: number;
  slots: QueueSlot[];
}

export interface QueueOpsTrace {
  module: 'co1_stack_queue';
  op: 'queue_ops';
  queueType: string;
  time_us: number;
  clock_ms: number;
  steps: QueueStep[];
}

export interface GanttBlock {
  job: string;
  worker: string;
  start: number;
  end: number;
}

export interface SchedMetric {
  name: string;
  arrival: number;
  burst: number;
  priority: number;
  urgent: boolean;
  completion: number;
  turnaround: number;
  waiting: number;
}

export interface SchedStep extends StepTelemetry {
  step: number;
  algo: string;
  action: string;
  message: string;
  time: number;
  front: number;
  rear: number;
  running: string;
  queue: string[];
  remaining: { name: string; rem: number; done: boolean }[];
}

export interface ScheduleTrace {
  module: 'co1_stack_queue';
  op: 'schedule';
  algo: string;
  quantum: number;
  avg_waiting_time: number;
  avg_turnaround_time: number;
  time_us: number;
  clock_ms: number;
  gantt: GanttBlock[];
  metrics: SchedMetric[];
  steps: SchedStep[];
}

export interface StackStep extends StepTelemetry {
  step: number;
  action: string;
  message: string;
  scanIndex: number;
  top: number;
  capacity?: number;
  token: string;
  output?: string;
  postfix?: string;
  phase?: 'CONVERT' | 'EVAL';
  stack: (string | number)[];
}

export interface StackTrace {
  module: 'co1_stack_queue';
  op: 'stack_ops' | 'reverse' | 'delimiters' | 'infix_postfix' | 'postfix_eval';
  input?: string;
  result?: string;
  infix?: string;
  postfix?: string;
  balanced?: boolean;
  errorIndex?: number;
  reason?: string;
  evaluated?: boolean;
  evalResult?: number;
  hasVariables?: boolean;
  complexity?: Record<string, string>;
  time_us: number;
  clock_ms: number;
  steps: StackStep[];
}

/* ---------------- CO2 Types ---------------- */
export interface SllNodeItem {
  id: number;
  data: number;
  addr: string;
  nextId: number;
  nextAddr: string;
}

export interface SllStep extends StepTelemetry {
  step: number;
  action: string;
  message: string;
  length: number;
  mallocCount: number;
  freeCount: number;
  pointers: {
    head: string;
    curr: string;
    prev: string;
    highlight: string;
    currId: number;
    prevId: number;
    highlightId: number;
  };
  rewire: string;
  nodes: SllNodeItem[];
}

export interface SllTrace {
  module: 'co2_linked_list';
  op: 'sll';
  finalLength: number;
  mallocCount: number;
  freeCount: number;
  time_us: number;
  clock_ms: number;
  steps: SllStep[];
}

export interface PolyNodeItem {
  id: number;
  coeff: number;
  exp: number;
  addr: string;
  prevId: number;
  prevAddr: string;
  nextId: number;
  nextAddr: string;
}

export interface PolyStep extends StepTelemetry {
  step: number;
  action: string;
  message: string;
  activeIds: { p1: number; p2: number; res: number };
  evalSum: number;
  poly1: PolyNodeItem[];
  poly2: PolyNodeItem[];
  result: PolyNodeItem[];
}

export interface PolyTrace {
  module: 'co2_linked_list';
  op: 'poly';
  mode: string;
  poly1Text: string;
  poly2Text: string;
  resultText: string;
  x: number;
  evalResult: number;
  time_us: number;
  clock_ms: number;
  steps: PolyStep[];
}

/* ---------------- CO3 Types ---------------- */
export interface BstNodeItem {
  id: number;
  data: number;
  addr: string;
  leftId: number;
  rightId: number;
  parentId: number;
  depth: number;
  xOrder: number;
}

export interface BstStep extends StepTelemetry {
  step: number;
  action: string;
  message: string;
  activeNodeId: number;
  rootId: number;
  mallocCount: number;
  freeCount: number;
  visitedOrder: number[];
  auxName: string;
  auxItems: number[];
  nodes: BstNodeItem[];
}

export interface BstTrace {
  module: 'co3_tree_graph';
  op: 'bst';
  mallocCount: number;
  freeCount: number;
  time_us: number;
  clock_ms: number;
  steps: BstStep[];
}

export interface GraphRelaxEdge {
  u: number;
  v: number;
  weight: number;
  oldDist: number;
  newDist: number;
  relaxed: boolean;
}

export interface GraphStep extends StepTelemetry {
  step: number;
  algo: string;
  action: string;
  message: string;
  currentVertex: number;
  visited: number[];
  visitOrder: number[];
  frontier: number[];
  distances: number[];
  parents: number[];
  relaxEdge: GraphRelaxEdge | null;
}

export interface GraphTrace {
  module: 'co3_tree_graph';
  op: 'graph';
  algo: string;
  vertices: number;
  directed: boolean;
  start: number;
  time_us: number;
  clock_ms: number;
  adjMatrix: number[][];
  adjList: { vertex: number; edges: { to: number; weight: number; addr: string }[] }[];
  finalDistances: number[];
  finalParents: number[];
  steps: GraphStep[];
}

/* ---------------- CO4 Types ---------------- */
export interface SearchStep extends StepTelemetry {
  step: number;
  algo: string;
  action: string;
  message: string;
  array: number[];
  current: number;
  low: number;
  mid: number;
  high: number;
  offset: number;
  fibM: number;
  fibM1: number;
  fibM2: number;
  comparisons: number;
  foundIndex: number;
  sentinelVal: number;
}

export interface SearchTrace {
  module: 'co4_search_sort';
  op: 'search';
  algo: string;
  case: string;
  target: number;
  autoSorted: boolean;
  foundIndex: number;
  comparisons: number;
  time_us: number;
  clock_ms: number;
  steps: SearchStep[];
}

export interface SortStep extends StepTelemetry {
  step: number;
  algo: string;
  action: string;
  message: string;
  array: number[];
  compareA: number;
  compareB: number;
  swapA: number;
  swapB: number;
  pivot: number;
  rangeLow: number;
  rangeHigh: number;
  comparisons: number;
  swaps: number;
  sorted: number[];
}

export interface SortTrace {
  module: 'co4_search_sort';
  op: 'sort';
  algo: string;
  n: number;
  comparisons: number;
  swaps: number;
  time_us: number;
  clock_ms: number;
  steps: SortStep[];
}

export interface BenchmarkAlgoStat {
  comparisons: number;
  swaps: number;
  time_us: number;
  clock_ms: number;
}

export interface BenchmarkRow {
  n: number;
  algorithms: Record<'Bubble' | 'Selection' | 'Insertion' | 'Merge' | 'Quick', BenchmarkAlgoStat>;
}

export interface BenchmarkTrace {
  module: 'co4_search_sort';
  op: 'benchmark';
  order: string;
  results: BenchmarkRow[];
  total_time_us: number;
  total_clock_ms: number;
}
