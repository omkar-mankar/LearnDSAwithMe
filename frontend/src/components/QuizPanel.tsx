import React, { useState } from 'react';
import { CheckCircle2, GraduationCap, RefreshCw, XCircle } from 'lucide-react';
import type {
  BstTrace,
  ModuleId,
  SearchTrace,
  SllTrace,
  StackTrace
} from '../types/trace';
import { runCModule } from '../api/client';

interface QuizQuestion {
  prompt: string;
  context: string;
  options: string[];
  correctAnswer: string;
  explanation: string;
}

interface QuizPanelProps {
  moduleId: ModuleId;
  onAnswerRecorded?: (isCorrect: boolean) => void;
}

export const QuizPanel: React.FC<QuizPanelProps> = ({ moduleId, onAnswerRecorded }) => {
  const [question, setQuestion] = useState<QuizQuestion | null>(null);
  const [selected, setSelected] = useState<string | null>(null);
  const [loading, setLoading] = useState(false);
  const [score, setScore] = useState({ correct: 0, total: 0 });
  const [error, setError] = useState<string | null>(null);

  const generateFromC = async () => {
    setLoading(true);
    setSelected(null);
    setError(null);
    try {
      if (moduleId === 'co1_stack_queue') {
        const exprs = ['(3 + 4) * 5', '2 + 3 * 4 - 1', '(8 - 2) * (1 + 3)', '5 * (6 + 2) / 4'];
        const expr = exprs[Math.floor(Math.random() * exprs.length)];
        const trace = await runCModule<StackTrace>('co1_stack_queue', 'infix_postfix', { input: expr });
        const convSteps = trace.steps.filter((s) => s.phase === 'CONVERT' && s.token);
        const idx = Math.min(Math.max(1, Math.floor(convSteps.length / 2)), convSteps.length - 2);
        const cur = convSteps[idx];
        const nxt = convSteps[idx + 1];
        const correct = `[${nxt.stack.join(', ') || 'empty'}]`;
        const fake1 = `[${cur.stack.join(', ') || 'empty'}]`;
        const fake2 = `[${[...nxt.stack, nxt.token].join(', ')}]`;
        const fake3 = `[${nxt.stack.slice(0, -1).join(', ') || 'empty'}]`;
        const opts = Array.from(new Set([correct, fake1, fake2, fake3])).slice(0, 4);
        while (opts.length < 4) opts.push(`[op${opts.length}]`);
        opts.sort(() => Math.random() - 0.5);
        setQuestion({
          prompt: `Infix-to-Postfix ("${expr}"): After reading "${nxt.token}", what will be on the Operator Stack?`,
          context: `Before "${nxt.token}", stack = [${cur.stack.join(', ') || 'empty'}], postfix = "${cur.postfix}"`,
          options: opts,
          correctAnswer: correct,
          explanation: `${nxt.message}. Postfix output becomes "${nxt.postfix}".`
        });
      } else if (moduleId === 'co2_linked_list') {
        const val = 15 + Math.floor(Math.random() * 50);
        const trace = await runCModule<SllTrace>('co2_linked_list', 'sll', {
          init: '10,20,30,40',
          ops: `IB ${val},DV 20,IE 99`
        });
        const step = trace.steps[1];
        const correct = `${step.nodes[0]?.data} (${step.nodes[0]?.addr})`;
        const opts = [
          correct,
          `10 (${step.nodes[1]?.addr || '0x0'})`,
          `20 (${step.nodes[2]?.addr || '0x0'})`,
          `NULL`
        ];
        opts.sort(() => Math.random() - 0.5);
        setQuestion({
          prompt: `List [10 → 20 → 30 → 40]: After inserting ${val} at the start (head), what does head point to?`,
          context: `C allocated a new node for ${val} and updated the head pointer.`,
          options: opts,
          correctAnswer: correct,
          explanation: `${step.message}. Its real memory address is ${step.nodes[0]?.addr}.`
        });
      } else if (moduleId === 'co3_tree_graph') {
        const opsList = ['INORDER', 'PREORDER', 'POSTORDER', 'LEVELORDER'];
        const trav = opsList[Math.floor(Math.random() * opsList.length)];
        const trace = await runCModule<BstTrace>('co3_tree_graph', 'bst', {
          init: '50,30,70,20,40,60,80',
          ops: trav
        });
        const visitSteps = trace.steps.filter((s) => s.visitedOrder.length > 0);
        const k = Math.min(2, visitSteps.length - 2);
        const cur = visitSteps[k];
        const nxt = visitSteps[k + 1];
        const nextVal = nxt.visitedOrder[nxt.visitedOrder.length - 1];
        const allNodes = [20, 30, 40, 50, 60, 70, 80];
        const distractors = allNodes.filter((n) => n !== nextVal && !cur.visitedOrder.includes(n)).slice(0, 3);
        const opts = [String(nextVal), ...distractors.map(String)];
        while (opts.length < 4) opts.push(String(allNodes[opts.length]));
        opts.sort(() => Math.random() - 0.5);
        setQuestion({
          prompt: `BST [50, 30, 70, 20, 40, 60, 80] — ${trav}: Visited so far: [${cur.visitedOrder.join(', ')}]. Which number is visited NEXT?`,
          context: `Verified directly by the C ${trav} traversal.`,
          options: opts,
          correctAnswer: String(nextVal),
          explanation: `${nxt.message}. Order so far: [${nxt.visitedOrder.join(', ')}].`
        });
      } else {
        const arr = '5, 12, 19, 27, 34, 48, 56, 71, 88';
        const targets = [12, 34, 71, 99];
        const target = targets[Math.floor(Math.random() * targets.length)];
        const trace = await runCModule<SearchTrace>('co4_search_sort', 'search', {
          algo: 'binary',
          case: 'custom',
          array: arr,
          target
        });
        const correct = String(trace.comparisons);
        const opts = Array.from(
          new Set([
            correct,
            String(Math.max(1, trace.comparisons - 1)),
            String(trace.comparisons + 1),
            String(trace.comparisons + 2)
          ])
        );
        opts.sort(() => Math.random() - 0.5);
        setQuestion({
          prompt: `Binary Search on [${arr}] looking for ${target}: How many comparisons does it take?`,
          context: `${target} is ${trace.foundIndex >= 0 ? `at index ${trace.foundIndex}` : 'not in the list'}.`,
          options: opts,
          correctAnswer: correct,
          explanation: `Binary Search in C took ${trace.comparisons} comparison(s).`
        });
      }
    } catch (err) {
      setError(err instanceof Error ? err.message : 'Could not load quiz question');
    } finally {
      setLoading(false);
    }
  };

  const handleSelect = (opt: string) => {
    if (selected || !question) return;
    const isRight = opt === question.correctAnswer;
    setSelected(opt);
    setScore((s) => ({
      correct: s.correct + (isRight ? 1 : 0),
      total: s.total + 1
    }));
    onAnswerRecorded?.(isRight);
  };

  return (
    <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs">
      <div className="flex flex-wrap items-center justify-between gap-2 mb-3">
        <div className="flex items-center gap-2">
          <GraduationCap className="h-5 w-5 text-indigo-600" />
          <h3 className="text-sm font-semibold text-slate-900">
            Quick Understanding Check
          </h3>
          {score.total > 0 && (
            <span className="rounded-full bg-indigo-50 px-2.5 py-0.5 text-xs font-semibold text-indigo-700 border border-indigo-200">
              Score: {score.correct} / {score.total}
            </span>
          )}
        </div>
        <button
          onClick={generateFromC}
          disabled={loading}
          className="flex items-center gap-1.5 rounded-lg bg-indigo-50 px-3 py-1.5 text-xs font-semibold text-indigo-700 border border-indigo-200 hover:bg-indigo-100 transition disabled:opacity-50"
        >
          <RefreshCw className={`h-3.5 w-3.5 ${loading ? 'animate-spin' : ''}`} />
          {question ? 'Try Another Question' : 'Test Yourself'}
        </button>
      </div>

      {error && <p className="text-xs text-rose-600">{error}</p>}

      {!question && !loading && (
        <p className="text-xs text-slate-500">
          Want to check what you learned? Click <strong className="text-indigo-700">Test Yourself</strong> for a quick question verified by the C engine.
        </p>
      )}

      {question && (
        <div className="space-y-3">
          <div className="rounded-lg bg-slate-50 border border-slate-200 p-3">
            <p className="text-sm font-medium text-slate-900">{question.prompt}</p>
            <p className="mt-1 font-mono text-xs text-slate-500">{question.context}</p>
          </div>

          <div className="grid grid-cols-1 sm:grid-cols-2 gap-2">
            {question.options.map((opt) => {
              const isChosen = selected === opt;
              const isCorrect = opt === question.correctAnswer;
              let cls =
                'border-slate-200 bg-white text-slate-800 hover:border-indigo-400 hover:bg-indigo-50/40';
              if (selected) {
                if (isCorrect) cls = 'border-emerald-500 bg-emerald-50 text-emerald-900 font-semibold';
                else if (isChosen) cls = 'border-rose-400 bg-rose-50 text-rose-900';
                else cls = 'border-slate-200 bg-slate-50 text-slate-400';
              }
              return (
                <button
                  key={opt}
                  onClick={() => handleSelect(opt)}
                  disabled={!!selected}
                  className={`flex items-center justify-between rounded-lg border px-3 py-2.5 text-left font-mono text-xs transition ${cls}`}
                >
                  <span>{opt}</span>
                  {selected && isCorrect && <CheckCircle2 className="h-4 w-4 text-emerald-600 shrink-0" />}
                  {selected && isChosen && !isCorrect && <XCircle className="h-4 w-4 text-rose-500 shrink-0" />}
                </button>
              );
            })}
          </div>

          {selected && (
            <div className="rounded-lg border border-slate-200 bg-slate-50 px-3 py-2 text-xs text-slate-700">
              <strong className={selected === question.correctAnswer ? 'text-emerald-700' : 'text-rose-700'}>
                {selected === question.correctAnswer ? 'Correct! ' : 'Not quite — '}
              </strong>
              {question.explanation}
            </div>
          )}
        </div>
      )}
    </div>
  );
};
