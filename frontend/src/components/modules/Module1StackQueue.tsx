import React, { useCallback, useEffect, useState } from 'react';
import { ArrowRightLeft, Cpu, Layers, Plus, RotateCcw, Trash2 } from 'lucide-react';
import { runCModule } from '../../api/client';
import type { InspectorPayload, QueueOpsTrace, ScheduleTrace, StackTrace } from '../../types/trace';
import { PlaybackControls } from '../PlaybackControls';
import { ConceptBanner } from '../ConceptBanner';
import { NarrationBanner } from '../NarrationBanner';
import { StateLegend } from '../StateLegend';
import { QuickPresetsBar, type StudentPreset } from '../QuickPresetsBar';
import { usePredictPlayback } from '../../hooks/usePredictPlayback';

const CO1_PRESETS: StudentPreset[] = [
  { id: 'balanced', label: 'Balanced Check: {[a + b] * (c - d)}' },
  { id: 'unbalanced', label: 'Unbalanced Error: {[a + b)}' },
  { id: 'postfix_direct', label: 'Postfix Eval: 55+2/' },
  { id: 'infix', label: 'Math Eval: (3 + 4) * 5 - 6 / 2' },
  { id: 'rr', label: 'CPU Round Robin (Assign 1)' },
  { id: 'fcfs', label: 'CPU FCFS (Assign 1)' },
  { id: 'deque_sjf', label: 'Deque: Short-Front / Long-Rear' },
  { id: 'sjf', label: 'Priority Queue: SJF (Assign 1)' },
  { id: 'circular', label: 'Circular Queue Wrap-Around' }
];

interface Props {
  onTelemetryUpdate: (payload: InspectorPayload) => void;
}

type SubTab = 'schedule' | 'queue_ops' | 'stack_apps';

interface JobRow {
  name: string;
  arrival: number;
  burst: number;
  priority: number;
  urgent: boolean;
}

const JOB_COLORS = [
  'bg-blue-100 border-blue-300 text-blue-900',
  'bg-emerald-100 border-emerald-300 text-emerald-900',
  'bg-amber-100 border-amber-300 text-amber-900',
  'bg-violet-100 border-violet-300 text-violet-900',
  'bg-rose-100 border-rose-300 text-rose-900'
];

export const Module1StackQueue: React.FC<Props> = ({ onTelemetryUpdate }) => {
  const [subTab, setSubTab] = useState<SubTab>('queue_ops');
  const [activePreset, setActivePreset] = useState<string>('circular');
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState<string | null>(null);

  // Schedule state
  const [schedAlgo, setSchedAlgo] = useState<'fcfs' | 'rr' | 'deque_steal' | 'deque_sjf' | 'priority' | 'sjf'>('rr');
  const [quantum, setQuantum] = useState(2);
  const [jobs, setJobs] = useState<JobRow[]>([
    { name: 'P1', arrival: 0, burst: 5, priority: 2, urgent: false },
    { name: 'P2', arrival: 1, burst: 3, priority: 1, urgent: true },
    { name: 'P3', arrival: 2, burst: 4, priority: 3, urgent: false },
    { name: 'P4', arrival: 3, burst: 2, priority: 2, urgent: false }
  ]);
  const [schedTrace, setSchedTrace] = useState<ScheduleTrace | null>(null);

  // Queue ops state
  const [queueType, setQueueType] = useState<'linear' | 'circular' | 'deque' | 'priority'>('circular');
  const [queueCap, setQueueCap] = useState(6);
  const [queueVal, setQueueVal] = useState(42);
  const [queuePrio, setQueuePrio] = useState(1);
  const [queueOpsList, setQueueOpsList] = useState<string[]>(['ENQ 10', 'ENQ 20', 'ENQ 30', 'DEQ', 'ENQ 40']);
  const [queueTrace, setQueueTrace] = useState<QueueOpsTrace | null>(null);

  // Stack apps state
  const [stackApp, setStackApp] = useState<'infix_postfix' | 'postfix_eval' | 'delimiters' | 'reverse' | 'stack_ops'>('infix_postfix');
  const [stackInput, setStackInput] = useState('(12 + 3) * 4 - 6 / 2');
  const [stackPushVal, setStackPushVal] = useState(25);
  const [stackOpsList, setStackOpsList] = useState<string[]>(['PUSH 10', 'PUSH 25', 'PUSH 40', 'POP']);
  const [stackTrace, setStackTrace] = useState<StackTrace | null>(null);

  const totalSteps =
    subTab === 'schedule'
      ? schedTrace?.steps.length || 0
      : subTab === 'queue_ops'
      ? queueTrace?.steps.length || 0
      : stackTrace?.steps.length || 0;

  const getStepTag = useCallback(
    (idx: number) => {
      if (subTab === 'schedule') return schedTrace?.steps[idx]?.operation_tag;
      if (subTab === 'queue_ops') return queueTrace?.steps[idx]?.operation_tag;
      return stackTrace?.steps[idx]?.operation_tag;
    },
    [subTab, schedTrace, queueTrace, stackTrace]
  );

  const pb = usePredictPlayback(totalSteps, getStepTag);

  const runSchedule = useCallback(async (algo = schedAlgo, q = quantum, jList = jobs) => {
    setLoading(true);
    setError(null);
    pb.reset();
    try {
      const jobsStr = jList
        .map((j) => `${j.name || 'P'}:${j.arrival}:${j.burst}:${j.priority}:${j.urgent ? 1 : 0}`)
        .join(',');
      const res = await runCModule<ScheduleTrace>('co1_stack_queue', 'schedule', {
        algo,
        quantum: q,
        jobs: jobsStr
      });
      setSchedTrace(res);
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Execution failed');
    } finally {
      setLoading(false);
    }
  }, [schedAlgo, quantum, jobs]);

  const runQueueOps = useCallback(async (qt = queueType, cap = queueCap, ops = queueOpsList, jumpToEnd = false) => {
    setLoading(true);
    setError(null);
    pb.setIsPlaying(false);
    try {
      const res = await runCModule<QueueOpsTrace>('co1_stack_queue', 'queue_ops', {
        queue_type: qt,
        capacity: cap,
        ops: ops.join(',')
      });
      setQueueTrace(res);
      pb.setStepIdx(jumpToEnd ? Math.max(0, res.steps.length - 1) : 0);
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Execution failed');
    } finally {
      setLoading(false);
    }
  }, [queueType, queueCap, queueOpsList]);

  const runStackApp = useCallback(async (app = stackApp, inp = stackInput, sOps = stackOpsList, jumpToEnd = false) => {
    setLoading(true);
    setError(null);
    pb.setIsPlaying(false);
    try {
      const params: Record<string, string | number> =
        app === 'stack_ops' ? { ops: sOps.join(','), capacity: 8 } : { input: inp };
      const res = await runCModule<StackTrace>('co1_stack_queue', app, params);
      setStackTrace(res);
      pb.setStepIdx(jumpToEnd ? Math.max(0, res.steps.length - 1) : 0);
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Execution failed');
    } finally {
      setLoading(false);
    }
  }, [stackApp, stackInput, stackOpsList]);

  useEffect(() => {
    if (subTab === 'schedule') runSchedule();
    else if (subTab === 'queue_ops') runQueueOps();
    else runStackApp();
  }, [subTab]);

  useEffect(() => {
    const idx = pb.stepIdx;
    if (subTab === 'schedule' && schedTrace && schedTrace.steps[idx]) {
      const s = schedTrace.steps[idx];
      const prev = idx > 0 ? schedTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: 'schedule',
        activeAlgo: s.algo,
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || { time: s.time, front: s.front, rear: s.rear, running: s.running },
        prevVariables: prev?.variables,
        timeUs: schedTrace.time_us,
        clockMs: schedTrace.clock_ms
      });
    } else if (subTab === 'queue_ops' && queueTrace && queueTrace.steps[idx]) {
      const s = queueTrace.steps[idx];
      const prev = idx > 0 ? queueTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: 'queue_ops',
        activeAlgo: s.queueType,
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || { front: s.front, rear: s.rear, count: s.count, capacity: s.capacity },
        prevVariables: prev?.variables,
        timeUs: queueTrace.time_us,
        clockMs: queueTrace.clock_ms
      });
    } else if (subTab === 'stack_apps' && stackTrace && stackTrace.steps[idx]) {
      const s = stackTrace.steps[idx];
      const prev = idx > 0 ? stackTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: stackApp,
        activeAlgo: stackApp,
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || { top: s.top, scanIndex: s.scanIndex, token: s.token },
        prevVariables: prev?.variables,
        timeUs: stackTrace.time_us,
        clockMs: stackTrace.clock_ms
      });
    }
  }, [subTab, pb.stepIdx, schedTrace, queueTrace, stackTrace, stackApp, onTelemetryUpdate]);

  const appendQueueOp = (op: string) => {
    const next = [...queueOpsList, op];
    setQueueOpsList(next);
    runQueueOps(queueType, queueCap, next, true);
  };

  const handleQueueTypeChange = (qt: typeof queueType) => {
    setQueueType(qt);
    const defaultOps =
      qt === 'deque'
        ? ['IR 10', 'IF 99', 'IR 20', 'DF']
        : qt === 'priority'
        ? ['ENQ 101:3', 'ENQ 102:1', 'ENQ 103:2', 'DEQ']
        : ['ENQ 10', 'ENQ 20', 'ENQ 30', 'DEQ', 'ENQ 40'];
    setQueueOpsList(defaultOps);
    runQueueOps(qt, queueCap, defaultOps, false);
  };

  const handleStackAppChange = (app: typeof stackApp) => {
    setStackApp(app);
    const defInp =
      app === 'infix_postfix'
        ? '(12 + 3) * 4 - 6 / 2'
        : app === 'postfix_eval'
        ? '55+2/'
        : app === 'delimiters'
        ? '{[a+(b*c)]-(d/e)}'
        : app === 'reverse'
        ? 'ALGORITHM'
        : '';
    setStackInput(defInp);
    runStackApp(app, defInp, stackOpsList, false);
  };

  const curSched = schedTrace?.steps[pb.stepIdx];
  const curQueue = queueTrace?.steps[pb.stepIdx];
  const curStack = stackTrace?.steps[pb.stepIdx];
  const activeStep = subTab === 'schedule' ? curSched : subTab === 'queue_ops' ? curQueue : curStack;

  const jobColorMap = new Map<string, string>();
  jobs.forEach((j, idx) => jobColorMap.set(j.name, JOB_COLORS[idx % JOB_COLORS.length]));

  const handleSelectPreset = (id: string) => {
    setActivePreset(id);
    if (id === 'balanced') {
      setSubTab('stack_apps');
      setStackApp('delimiters');
      setStackInput('{[a + b] * (c - d)}');
      runStackApp('delimiters', '{[a + b] * (c - d)}', stackOpsList, false);
    } else if (id === 'unbalanced') {
      setSubTab('stack_apps');
      setStackApp('delimiters');
      setStackInput('{[a + b)}');
      runStackApp('delimiters', '{[a + b)}', stackOpsList, false);
    } else if (id === 'postfix_direct') {
      setSubTab('stack_apps');
      setStackApp('postfix_eval');
      setStackInput('55+2/');
      runStackApp('postfix_eval', '55+2/', stackOpsList, false);
    } else if (id === 'infix') {
      setSubTab('stack_apps');
      setStackApp('infix_postfix');
      setStackInput('(3 + 4) * 5 - 6 / 2');
      runStackApp('infix_postfix', '(3 + 4) * 5 - 6 / 2', stackOpsList, false);
    } else if (id === 'rr' || id === 'fcfs' || id === 'deque_sjf' || id === 'sjf') {
      const presetJobs: JobRow[] =
        id === 'deque_sjf' || id === 'sjf'
          ? [
              { name: 'J1', arrival: 0, burst: 6, priority: 2, urgent: false },
              { name: 'J2', arrival: 0, burst: 2, priority: 1, urgent: true },
              { name: 'J3', arrival: 0, burst: 4, priority: 3, urgent: false }
            ]
          : [
              { name: 'J1', arrival: 0, burst: 5, priority: 2, urgent: false },
              { name: 'J2', arrival: 0, burst: 3, priority: 1, urgent: true },
              { name: 'J3', arrival: 0, burst: 4, priority: 3, urgent: false }
            ];
      setSubTab('schedule');
      setSchedAlgo(id);
      setQuantum(2);
      setJobs(presetJobs);
      runSchedule(id, 2, presetJobs);
    } else if (id === 'circular') {
      const ops = ['ENQ 10', 'ENQ 20', 'ENQ 30', 'DEQ', 'ENQ 40', 'ENQ 50', 'DEQ', 'ENQ 60'];
      setSubTab('queue_ops');
      setQueueType('circular');
      setQueueCap(5);
      setQueueOpsList(ops);
      runQueueOps('circular', 5, ops, false);
    }
  };

  return (
    <div className="space-y-2.5">
      <QuickPresetsBar presets={CO1_PRESETS} activeId={activePreset} onSelect={handleSelectPreset} />
      <div className="flex flex-wrap gap-1.5">
        <button
          onClick={() => setSubTab('queue_ops')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'queue_ops'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <ArrowRightLeft className="h-4 w-4" />
          Queue Playground
        </button>
        <button
          onClick={() => setSubTab('schedule')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'schedule'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <Cpu className="h-4 w-4" />
          CPU &amp; Job Scheduling
        </button>
        <button
          onClick={() => setSubTab('stack_apps')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'stack_apps'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <Layers className="h-4 w-4" />
          Stack &amp; Math Expressions
        </button>
      </div>

      <ConceptBanner conceptKey={subTab} />

      {/* Controls */}
      <div className="rounded-lg border border-slate-200 bg-white p-3 shadow-2xs space-y-2">
        {subTab === 'queue_ops' && (
          <div className="flex flex-wrap items-end gap-3">
            <div>
              <label className="block text-xs font-medium text-slate-600 mb-1">Queue Type</label>
              <select
                value={queueType}
                onChange={(e) => handleQueueTypeChange(e.target.value as typeof queueType)}
                className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-medium text-slate-800"
              >
                <option value="linear">Linear Queue</option>
                <option value="circular">Circular Queue</option>
                <option value="deque">Deque (Double-Ended)</option>
                <option value="priority">Priority Queue</option>
              </select>
            </div>
            <div>
              <label className="block text-xs font-medium text-slate-600 mb-1">Slots</label>
              <input
                type="number"
                min={3}
                max={10}
                value={queueCap}
                onChange={(e) => {
                  const c = Math.max(3, Math.min(10, Number(e.target.value) || 6));
                  setQueueCap(c);
                  runQueueOps(queueType, c, queueOpsList, false);
                }}
                className="w-16 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
              />
            </div>
            <div>
              <label className="block text-xs font-medium text-slate-600 mb-1">Value</label>
              <input
                type="number"
                value={queueVal}
                onChange={(e) => setQueueVal(Number(e.target.value))}
                className="w-20 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
              />
            </div>
            {queueType === 'priority' && (
              <div>
                <label className="block text-xs font-medium text-slate-600 mb-1">Priority</label>
                <input
                  type="number"
                  min={1}
                  max={9}
                  value={queuePrio}
                  onChange={(e) => setQueuePrio(Number(e.target.value) || 1)}
                  className="w-16 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
                />
              </div>
            )}

            <div className="flex flex-wrap gap-2">
              {queueType === 'deque' ? (
                <>
                  <button onClick={() => appendQueueOp(`IF ${queueVal}`)} className="rounded-lg bg-blue-600 px-3 py-2 text-xs font-semibold text-white hover:bg-blue-700">+ Front</button>
                  <button onClick={() => appendQueueOp(`IR ${queueVal}`)} className="rounded-lg bg-blue-600 px-3 py-2 text-xs font-semibold text-white hover:bg-blue-700">+ Rear</button>
                  <button onClick={() => appendQueueOp('DF')} className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-semibold text-slate-700 hover:bg-slate-50">− Front</button>
                  <button onClick={() => appendQueueOp('DR')} className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-semibold text-slate-700 hover:bg-slate-50">− Rear</button>
                </>
              ) : (
                <>
                  <button
                    onClick={() => appendQueueOp(queueType === 'priority' ? `ENQ ${queueVal}:${queuePrio}` : `ENQ ${queueVal}`)}
                    className="rounded-lg bg-blue-600 px-3 py-2 text-xs font-semibold text-white hover:bg-blue-700"
                  >
                    + Enqueue ({queueVal})
                  </button>
                  <button
                    onClick={() => appendQueueOp('DEQ')}
                    className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-semibold text-slate-700 hover:bg-slate-50"
                  >
                    − Dequeue
                  </button>
                </>
              )}
              <button
                onClick={() => {
                  setQueueOpsList([]);
                  runQueueOps(queueType, queueCap, [], false);
                }}
                className="flex items-center gap-1 rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs text-slate-600 hover:bg-slate-50"
              >
                <RotateCcw className="h-3.5 w-3.5" />
                Clear
              </button>
            </div>
          </div>
        )}

        {subTab === 'schedule' && (
          <div className="space-y-3">
            <div className="flex flex-wrap items-end justify-between gap-3">
              <div className="flex flex-wrap items-end gap-3">
                <div>
                  <label className="block text-xs font-medium text-slate-600 mb-1">Scheduling Policy</label>
                  <select
                    value={schedAlgo}
                    onChange={(e) => {
                      const a = e.target.value as typeof schedAlgo;
                      setSchedAlgo(a);
                      runSchedule(a, quantum, jobs);
                    }}
                    className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-medium text-slate-800"
                  >
                    <option value="fcfs">FCFS (Linear Queue)</option>
                    <option value="rr">Round Robin (Circular Queue)</option>
                    <option value="deque_sjf">Deque (Short Front / Long Rear)</option>
                    <option value="deque_steal">Work-Stealing (Deque)</option>
                    <option value="sjf">SJF Scheduling (Priority Queue)</option>
                    <option value="priority">Priority Scheduling (PQ)</option>
                  </select>
                </div>
                {schedAlgo === 'rr' && (
                  <div>
                    <label className="block text-xs font-medium text-slate-600 mb-1">Quantum</label>
                    <input
                      type="number"
                      min={1}
                      max={10}
                      value={quantum}
                      onChange={(e) => setQuantum(Math.max(1, Number(e.target.value) || 1))}
                      className="w-20 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
                    />
                  </div>
                )}
              </div>

              <div className="flex gap-2">
                <button
                  onClick={() =>
                    setJobs((prev) => [
                      ...prev,
                      { name: `P${prev.length + 1}`, arrival: prev.length, burst: 3, priority: 2, urgent: false }
                    ])
                  }
                  className="flex items-center gap-1 rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-medium text-slate-700 hover:bg-slate-50"
                >
                  <Plus className="h-3.5 w-3.5" />
                  Add Task
                </button>
                <button
                  onClick={() => runSchedule()}
                  disabled={loading}
                  className="rounded-lg bg-blue-600 px-3.5 py-2 text-xs font-semibold text-white hover:bg-blue-700"
                >
                  Simulate
                </button>
              </div>
            </div>

            <div className="overflow-x-auto rounded-lg border border-slate-200">
              <table className="w-full text-left text-xs">
                <thead className="bg-slate-50 text-slate-600 border-b border-slate-200">
                  <tr>
                    <th className="py-1.5 px-2.5">Task</th>
                    <th className="py-1.5 px-2.5">Arrival</th>
                    <th className="py-1.5 px-2.5">Burst</th>
                    <th className="py-1.5 px-2.5">Prio</th>
                    <th className="py-1.5 px-2.5">Urgent</th>
                    <th className="py-1.5 px-2.5"></th>
                  </tr>
                </thead>
                <tbody className="divide-y divide-slate-100">
                  {jobs.map((job, idx) => (
                    <tr key={idx}>
                      <td className="py-1 px-2.5">
                        <input
                          value={job.name}
                          onChange={(e) => {
                            const next = [...jobs];
                            next[idx] = { ...job, name: e.target.value };
                            setJobs(next);
                          }}
                          className="w-14 rounded border border-slate-200 px-1.5 py-1 font-mono text-xs"
                        />
                      </td>
                      <td className="py-1 px-2.5">
                        <input
                          type="number"
                          min={0}
                          value={job.arrival}
                          onChange={(e) => {
                            const next = [...jobs];
                            next[idx] = { ...job, arrival: Math.max(0, Number(e.target.value)) };
                            setJobs(next);
                          }}
                          className="w-14 rounded border border-slate-200 px-1.5 py-1 font-mono text-xs"
                        />
                      </td>
                      <td className="py-1 px-2.5">
                        <input
                          type="number"
                          min={1}
                          value={job.burst}
                          onChange={(e) => {
                            const next = [...jobs];
                            next[idx] = { ...job, burst: Math.max(1, Number(e.target.value)) };
                            setJobs(next);
                          }}
                          className="w-14 rounded border border-slate-200 px-1.5 py-1 font-mono text-xs"
                        />
                      </td>
                      <td className="py-1 px-2.5">
                        <input
                          type="number"
                          min={1}
                          max={9}
                          value={job.priority}
                          onChange={(e) => {
                            const next = [...jobs];
                            next[idx] = { ...job, priority: Math.max(1, Number(e.target.value)) };
                            setJobs(next);
                          }}
                          className="w-14 rounded border border-slate-200 px-1.5 py-1 font-mono text-xs"
                        />
                      </td>
                      <td className="py-1 px-2.5">
                        <input
                          type="checkbox"
                          checked={job.urgent}
                          onChange={(e) => {
                            const next = [...jobs];
                            next[idx] = { ...job, urgent: e.target.checked };
                            setJobs(next);
                          }}
                          className="accent-blue-600"
                        />
                      </td>
                      <td className="py-1 px-2.5 text-right">
                        {jobs.length > 1 && (
                          <button onClick={() => setJobs(jobs.filter((_, i) => i !== idx))} className="text-slate-400 hover:text-rose-600">
                            <Trash2 className="h-3.5 w-3.5" />
                          </button>
                        )}
                      </td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>
          </div>
        )}

        {subTab === 'stack_apps' && (
          <div className="flex flex-wrap items-end gap-3">
            <div>
              <label className="block text-xs font-medium text-slate-600 mb-1">Choose Activity</label>
              <select
                value={stackApp}
                onChange={(e) => handleStackAppChange(e.target.value as typeof stackApp)}
                className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-medium text-slate-800"
              >
                <option value="infix_postfix">Infix → Postfix &amp; Evaluate</option>
                <option value="postfix_eval">Evaluate Postfix Directly</option>
                <option value="delimiters">Bracket &amp; Delimiter Matcher</option>
                <option value="reverse">String Reversal</option>
                <option value="stack_ops">Interactive Stack (Push / Pop)</option>
              </select>
            </div>

            {stackApp !== 'stack_ops' ? (
              <>
                <div className="flex-1 min-w-[180px]">
                  <label className="block text-xs font-medium text-slate-600 mb-1">Input</label>
                  <input
                    type="text"
                    value={stackInput}
                    onChange={(e) => setStackInput(e.target.value)}
                    className="w-full rounded-lg border border-slate-300 px-3 py-2 font-mono text-xs text-slate-800"
                  />
                </div>
                <button
                  onClick={() => runStackApp()}
                  disabled={loading}
                  className="rounded-lg bg-blue-600 px-3.5 py-2 text-xs font-semibold text-white hover:bg-blue-700"
                >
                  Visualize
                </button>
              </>
            ) : (
              <div className="flex flex-wrap items-end gap-2">
                <div>
                  <label className="block text-xs font-medium text-slate-600 mb-1">Value</label>
                  <input
                    type="number"
                    value={stackPushVal}
                    onChange={(e) => setStackPushVal(Number(e.target.value))}
                    className="w-20 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
                  />
                </div>
                <button
                  onClick={() => {
                    const next = [...stackOpsList, `PUSH ${stackPushVal}`];
                    setStackOpsList(next);
                    runStackApp('stack_ops', '', next, true);
                  }}
                  className="rounded-lg bg-blue-600 px-3 py-2 text-xs font-semibold text-white hover:bg-blue-700"
                >
                  Push {stackPushVal}
                </button>
                <button
                  onClick={() => {
                    const next = [...stackOpsList, 'POP'];
                    setStackOpsList(next);
                    runStackApp('stack_ops', '', next, true);
                  }}
                  className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-semibold text-slate-700 hover:bg-slate-50"
                >
                  Pop
                </button>
                <button
                  onClick={() => {
                    const next = [...stackOpsList, 'PEEK'];
                    setStackOpsList(next);
                    runStackApp('stack_ops', '', next, true);
                  }}
                  className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-semibold text-slate-700 hover:bg-slate-50"
                >
                  Peek
                </button>
              </div>
            )}
          </div>
        )}
      </div>

      {error && (
        <div className="rounded-lg border border-rose-200 bg-rose-50 p-3 text-xs text-rose-700">
          {error}
        </div>
      )}

      {/* Live Narration Banner */}
      <NarrationBanner
        stepNumber={pb.stepIdx + 1}
        totalSteps={totalSteps}
        operationTag={activeStep?.operation_tag || activeStep?.action}
        explanation={activeStep?.explanation || activeStep?.message}
        lineNumber={activeStep?.line_number || activeStep?.line}
        predictPaused={pb.predictPaused}
        predictPrompt={
          subTab === 'queue_ops'
            ? 'Click the slot index you expect C to update next, or reveal the next step.'
            : 'Think about what changes next, then click Reveal Next Step.'
        }
        predictFeedback={pb.predictFeedback}
        onRevealNext={pb.revealNext}
      />

      <PlaybackControls
        currentStep={pb.stepIdx}
        totalSteps={totalSteps}
        isPlaying={pb.isPlaying}
        speedMs={pb.speedMs}
        predictMode={pb.predictMode}
        onTogglePredictMode={pb.togglePredictMode}
        onPlayPause={pb.togglePlay}
        onPrev={pb.prev}
        onNext={pb.next}
        onReset={pb.reset}
        onSeek={pb.seek}
        onSpeedChange={pb.setSpeedMs}
      />

      <StateLegend />

      {/* Queue Visual */}
      {subTab === 'queue_ops' && curQueue && (
        <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs space-y-3">
          <div className="grid grid-cols-3 sm:grid-cols-6 gap-2.5">
            {curQueue.slots.map((slot, idx) => {
              const isFront = idx === curQueue.front;
              const isRear = idx === curQueue.rear;
              const isHighlight = idx === curQueue.highlightIndex;
              const isDeq = curQueue.operation_tag === 'DEQUEUE' || curQueue.operation_tag === 'DELETE_FRONT' || curQueue.operation_tag === 'DELETE_REAR';
              return (
                <button
                  key={idx}
                  type="button"
                  onClick={() => {
                    if (!pb.predictPaused || !queueTrace) return;
                    const nextS = queueTrace.steps[pb.stepIdx + 1];
                    const ok = nextS?.highlightIndex === idx;
                    pb.submitPrediction(
                      ok,
                      ok ? `Correct! Slot ${idx} is updated next.` : `C updates Slot ${nextS?.highlightIndex ?? 'none'} next.`
                    );
                  }}
                  className={`flex flex-col items-center justify-center rounded-xl border p-3 transition-all duration-300 ${
                    isHighlight
                      ? isDeq
                        ? 'border-rose-500 bg-rose-50 shadow-xs'
                        : 'border-blue-500 bg-blue-50 shadow-xs'
                      : slot.occupied
                      ? 'border-emerald-300 bg-emerald-50/40'
                      : 'border-slate-200 bg-slate-50/70'
                  } ${pb.predictPaused ? 'cursor-pointer hover:ring-2 hover:ring-indigo-300' : 'cursor-default'}`}
                >
                  <span className="text-[10px] font-mono text-slate-400 mb-1">Slot {idx}</span>
                  <span className="font-mono text-lg font-bold text-slate-900">
                    {slot.occupied ? slot.value : '—'}
                  </span>
                  {slot.occupied && slot.priority !== undefined && (
                    <span className="mt-1 rounded bg-indigo-100 px-1.5 py-0.5 text-[10px] font-semibold text-indigo-700">
                      P{slot.priority}
                    </span>
                  )}
                  <div className="mt-2 flex gap-1 min-h-[18px]">
                    {isFront && (
                      <span className="rounded bg-blue-600 px-1.5 py-0.5 text-[9px] font-bold text-white">
                        FRONT
                      </span>
                    )}
                    {isRear && (
                      <span className="rounded bg-amber-500 px-1.5 py-0.5 text-[9px] font-bold text-white">
                        REAR
                      </span>
                    )}
                  </div>
                </button>
              );
            })}
          </div>
        </div>
      )}

      {/* Schedule Visual */}
      {subTab === 'schedule' && schedTrace && curSched && (
        <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs space-y-4">
          <div className="grid grid-cols-1 md:grid-cols-2 gap-3">
            <div className="rounded-lg border border-slate-200 bg-slate-50 p-3">
              <div className="flex items-center justify-between mb-2 text-xs">
                <span className="font-semibold text-slate-700">Ready Queue</span>
                <span className="font-mono text-slate-500">front={curSched.front}, rear={curSched.rear}</span>
              </div>
              <div className="flex flex-wrap gap-1.5 min-h-[38px] items-center">
                {curSched.queue.length === 0 ? (
                  <span className="text-xs italic text-slate-400">Empty</span>
                ) : (
                  curSched.queue.map((qLabel, idx) => (
                    <span
                      key={`${qLabel}-${idx}`}
                      className={`rounded-md border px-2.5 py-1 font-mono text-xs font-semibold ${
                        jobColorMap.get(qLabel) || 'bg-white border-slate-300'
                      }`}
                    >
                      {qLabel}
                    </span>
                  ))
                )}
              </div>
            </div>

            <div className="rounded-lg border border-slate-200 bg-slate-50 p-3">
              <div className="flex items-center justify-between mb-2 text-xs">
                <span className="font-semibold text-slate-700">Task Progress</span>
                <span className="rounded bg-blue-100 px-2 py-0.5 font-mono text-xs font-bold text-blue-800">
                  CPU: {curSched.running}
                </span>
              </div>
              <div className="flex flex-wrap gap-1.5">
                {curSched.remaining.map((r) => (
                  <span
                    key={r.name}
                    className={`rounded-md border px-2 py-1 font-mono text-xs ${
                      r.done ? 'border-emerald-400 bg-emerald-50 text-emerald-800' : 'border-slate-200 bg-white text-slate-700'
                    }`}
                  >
                    {r.name}: {r.done ? 'Done' : `${r.rem} left`}
                  </span>
                ))}
              </div>
            </div>
          </div>

          <div>
            <div className="flex flex-wrap items-center justify-between gap-2 mb-2 text-xs">
              <span className="font-semibold uppercase tracking-wider text-slate-500">Gantt Timeline</span>
              <div className="flex gap-2 font-medium">
                <span className="rounded bg-blue-50 px-2 py-0.5 text-blue-800 border border-blue-200">
                  Avg Wait: {schedTrace.avg_waiting_time.toFixed(2)}
                </span>
                <span className="rounded bg-emerald-50 px-2 py-0.5 text-emerald-800 border border-emerald-200">
                  Avg TAT: {schedTrace.avg_turnaround_time.toFixed(2)}
                </span>
              </div>
            </div>
            <div className="flex w-full overflow-x-auto rounded-lg border border-slate-200 bg-slate-50 p-2 gap-1">
              {schedTrace.gantt.map((b, i) => {
                const dur = Math.max(1, b.end - b.start);
                const active = b.end <= curSched.time;
                const colorCls =
                  b.job === 'IDLE'
                    ? 'bg-slate-200 border-slate-300 text-slate-600'
                    : jobColorMap.get(b.job) || 'bg-blue-100 border-blue-300 text-blue-900';
                return (
                  <div
                    key={`${b.job}-${i}`}
                    style={{ flexGrow: dur, minWidth: `${dur * 34}px` }}
                    className={`rounded border px-2 py-1.5 text-center transition-opacity ${
                      active ? colorCls : 'bg-white border-slate-200 text-slate-400 opacity-45'
                    }`}
                  >
                    <div className="font-mono text-xs font-bold">{b.job}</div>
                    <div className="text-[10px] opacity-75">{b.start}–{b.end}</div>
                  </div>
                );
              })}
            </div>
          </div>
        </div>
      )}

      {/* Stack Visual */}
      {subTab === 'stack_apps' && stackTrace && curStack && (
        <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs">
          <div className="grid grid-cols-1 md:grid-cols-12 gap-4">
            <div className="md:col-span-5 flex flex-col items-center rounded-xl border border-slate-200 bg-slate-50 p-3.5">
              <div className="w-full flex items-center justify-between mb-2 text-xs">
                <span className="font-semibold text-slate-700">Stack</span>
                <span className="rounded bg-blue-100 px-2 py-0.5 font-mono text-blue-800 font-bold">
                  top = {curStack.top}
                </span>
              </div>

              <div className="w-full flex flex-col-reverse gap-1.5 min-h-[180px] justify-start border-x-2 border-b-2 border-slate-300 rounded-b-xl p-2 bg-white">
                {curStack.stack.length === 0 ? (
                  <div className="my-auto text-center text-xs italic text-slate-400">Empty</div>
                ) : (
                  curStack.stack.map((item, idx) => {
                    const isTop = idx === curStack.stack.length - 1;
                    return (
                      <div
                        key={idx}
                        className={`flex items-center justify-between rounded-lg border px-2.5 py-1.5 font-mono text-xs font-bold transition-all ${
                          isTop ? 'border-blue-500 bg-blue-50 text-blue-900' : 'border-slate-200 bg-slate-50 text-slate-700'
                        }`}
                      >
                        <span className="text-[10px] text-slate-400">[{idx}]</span>
                        <span>{String(item)}</span>
                        <span className="text-[10px] text-blue-600">{isTop ? 'TOP' : ''}</span>
                      </div>
                    );
                  })
                )}
              </div>
            </div>

            <div className="md:col-span-7 space-y-3">
              {stackTrace.input && (
                <div className="rounded-lg border border-slate-200 bg-slate-50 p-3">
                  <div className="text-xs font-medium text-slate-500 mb-1.5">Input Tape</div>
                  <div className="flex flex-wrap gap-1">
                    {stackTrace.input.split('').map((ch, idx) => (
                      <span
                        key={idx}
                        className={`inline-flex h-7 min-w-[24px] items-center justify-center rounded border font-mono text-xs font-bold px-1 ${
                          idx === curStack.scanIndex
                            ? 'border-amber-500 bg-amber-100 text-amber-900 scale-110'
                            : idx < curStack.scanIndex
                            ? 'border-slate-200 bg-slate-100 text-slate-400'
                            : 'border-slate-300 bg-white text-slate-800'
                        }`}
                      >
                        {ch === ' ' ? '␣' : ch}
                      </span>
                    ))}
                  </div>
                </div>
              )}

              <div className="grid grid-cols-2 gap-2.5">
                <div className="rounded-lg border border-slate-200 bg-slate-50 p-3">
                  <div className="text-[11px] text-slate-500">Token</div>
                  <div className="mt-0.5 font-mono text-base font-bold text-slate-900">{curStack.token || '—'}</div>
                </div>
                <div className="rounded-lg border border-slate-200 bg-slate-50 p-3">
                  <div className="text-[11px] text-slate-500">
                    {stackApp === 'delimiters' ? 'Status' : stackApp === 'reverse' ? 'Reversed' : 'Postfix'}
                  </div>
                  <div className="mt-0.5 font-mono text-xs font-bold text-blue-700 break-all">
                    {curStack.postfix ?? curStack.output ?? '—'}
                  </div>
                </div>
              </div>

              {stackApp === 'infix_postfix' && stackTrace.evaluated && (
                <div className="rounded-lg border border-emerald-300 bg-emerald-50 p-3 flex items-center justify-between">
                  <span className="text-xs font-semibold text-emerald-900">Evaluated Answer</span>
                  <span className="font-mono text-xl font-bold text-emerald-800">= {stackTrace.evalResult}</span>
                </div>
              )}
            </div>
          </div>
        </div>
      )}
    </div>
  );
};
