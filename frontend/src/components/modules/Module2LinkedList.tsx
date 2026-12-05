import React, { useCallback, useEffect, useState } from 'react';
import { ArrowRight, Link2, Plus, RotateCcw, Sigma, X } from 'lucide-react';
import { runCModule } from '../../api/client';
import type { InspectorPayload, PolyNodeItem, PolyTrace, SllTrace } from '../../types/trace';
import { PlaybackControls } from '../PlaybackControls';
import { ConceptBanner } from '../ConceptBanner';
import { NarrationBanner } from '../NarrationBanner';
import { StateLegend } from '../StateLegend';
import { QuickPresetsBar, type StudentPreset } from '../QuickPresetsBar';
import { usePredictPlayback } from '../../hooks/usePredictPlayback';

const CO2_PRESETS: StudentPreset[] = [
  { id: 'sll_head', label: 'SLL: Insert Head (5)' },
  { id: 'sll_mid', label: 'SLL: Insert Middle (25)' },
  { id: 'sll_del_head', label: 'SLL: Delete Head' },
  { id: 'sll_del_mid', label: 'SLL: Delete Middle (30)' },
  { id: 'poly_eval', label: 'Poly: 3x² + 2x + 5 at x=2' },
  { id: 'poly_add', label: 'Poly: Add P1(x) + P2(x)' }
];

interface Props {
  onTelemetryUpdate: (payload: InspectorPayload) => void;
}

type SubTab = 'sll' | 'poly';

interface Term {
  coeff: number;
  exp: number;
}

export const Module2LinkedList: React.FC<Props> = ({ onTelemetryUpdate }) => {
  const [subTab, setSubTab] = useState<SubTab>('sll');
  const [activePreset, setActivePreset] = useState<string>('sll_head');
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState<string | null>(null);

  const [sllInit] = useState('10,20,30,40');
  const [sllOpsList, setSllOpsList] = useState<string[]>(['IB 5', 'IE 50', 'SEARCH 20']);
  const [valInput, setValInput] = useState(25);
  const [posInput, setPosInput] = useState(2);
  const [sllTrace, setSllTrace] = useState<SllTrace | null>(null);

  const [polyMode, setPolyMode] = useState<'add' | 'eval' | 'traverse'>('add');
  const [p1Terms, setP1Terms] = useState<Term[]>([
    { coeff: 5, exp: 3 },
    { coeff: 4, exp: 2 },
    { coeff: -2, exp: 1 },
    { coeff: 7, exp: 0 }
  ]);
  const [p2Terms, setP2Terms] = useState<Term[]>([
    { coeff: 3, exp: 3 },
    { coeff: -4, exp: 2 },
    { coeff: 6, exp: 1 },
    { coeff: 1, exp: 0 }
  ]);
  const [newTerm, setNewTerm] = useState<{ target: 'p1' | 'p2'; coeff: number; exp: number }>({
    target: 'p1',
    coeff: 2,
    exp: 1
  });
  const [polyX, setPolyX] = useState(2);
  const [polyTrace, setPolyTrace] = useState<PolyTrace | null>(null);

  const totalSteps =
    subTab === 'sll' ? sllTrace?.steps.length || 0 : polyTrace?.steps.length || 0;

  const getStepTag = useCallback(
    (idx: number) =>
      subTab === 'sll' ? sllTrace?.steps[idx]?.operation_tag : polyTrace?.steps[idx]?.operation_tag,
    [subTab, sllTrace, polyTrace]
  );

  const pb = usePredictPlayback(totalSteps, getStepTag);

  const runSll = useCallback(async (ops = sllOpsList, jumpToLatestOp = false) => {
    setLoading(true);
    setError(null);
    pb.setIsPlaying(false);
    try {
      const prevLen = sllTrace?.steps.length || 0;
      const res = await runCModule<SllTrace>('co2_linked_list', 'sll', {
        init: sllInit,
        ops: ops.join(',')
      });
      setSllTrace(res);
      if (jumpToLatestOp && res.steps.length > prevLen) {
        pb.setStepIdx(prevLen);
        pb.setIsPlaying(true);
      } else {
        pb.setStepIdx(0);
      }
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Execution failed');
    } finally {
      setLoading(false);
    }
  }, [sllInit, sllOpsList, sllTrace]);

  const runPoly = useCallback(async (mode = polyMode, t1 = p1Terms, t2 = p2Terms, x = polyX) => {
    setLoading(true);
    setError(null);
    pb.reset();
    try {
      const toStr = (arr: Term[]) => arr.map((t) => `${t.coeff}:${t.exp}`).join(',') || '0:0';
      const res = await runCModule<PolyTrace>('co2_linked_list', 'poly', {
        mode,
        poly1: toStr(t1),
        poly2: toStr(t2),
        x
      });
      setPolyTrace(res);
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Execution failed');
    } finally {
      setLoading(false);
    }
  }, [polyMode, p1Terms, p2Terms, polyX]);

  useEffect(() => {
    if (subTab === 'sll') runSll(sllOpsList, false);
    else runPoly();
  }, [subTab]);

  useEffect(() => {
    const idx = pb.stepIdx;
    if (subTab === 'sll' && sllTrace && sllTrace.steps[idx]) {
      const s = sllTrace.steps[idx];
      const prev = idx > 0 ? sllTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: 'sll',
        activeAlgo: 'sll',
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || {
          head: s.pointers.head,
          curr: s.pointers.curr,
          prev: s.pointers.prev,
          length: s.length
        },
        prevVariables: prev?.variables,
        timeUs: sllTrace.time_us,
        clockMs: sllTrace.clock_ms
      });
    } else if (subTab === 'poly' && polyTrace && polyTrace.steps[idx]) {
      const s = polyTrace.steps[idx];
      const prev = idx > 0 ? polyTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: 'poly',
        activeAlgo: polyTrace.mode,
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || {
          p1Node: s.activeIds.p1,
          p2Node: s.activeIds.p2,
          resNode: s.activeIds.res,
          evalSum: s.evalSum
        },
        prevVariables: prev?.variables,
        timeUs: polyTrace.time_us,
        clockMs: polyTrace.clock_ms
      });
    }
  }, [subTab, pb.stepIdx, sllTrace, polyTrace, onTelemetryUpdate]);

  const triggerSllOp = (op: string) => {
    const next = [...sllOpsList, op];
    setSllOpsList(next);
    runSll(next, true);
  };

  const curSll = sllTrace?.steps[pb.stepIdx];
  const curPoly = polyTrace?.steps[pb.stepIdx];
  const activeStep = subTab === 'sll' ? curSll : curPoly;

  const POLY_ACCENT: Record<'blue' | 'amber' | 'emerald', string> = {
    blue: 'border-blue-500 bg-blue-50 shadow-xs',
    amber: 'border-amber-400 bg-amber-50 shadow-xs',
    emerald: 'border-emerald-500 bg-emerald-50 shadow-xs'
  };

  const renderPolyRow = (title: string, nodes: PolyNodeItem[], activeId: number, accent: 'blue' | 'amber' | 'emerald') => (
    <div className="rounded-lg border border-slate-200 bg-slate-50/70 p-3">
      <div className="text-xs font-semibold text-slate-700 mb-2 flex items-center justify-between">
        <span>{title}</span>
        <span className="text-[11px] font-normal text-slate-500">{nodes.length} terms</span>
      </div>
      <div className="flex flex-wrap items-center gap-2">
        {nodes.length === 0 ? (
          <span className="font-mono text-xs italic text-slate-400">Empty (0)</span>
        ) : (
          nodes.map((n, idx) => {
            const isAct = n.id === activeId;
            return (
              <React.Fragment key={n.id}>
                <div
                  className={`rounded-xl border px-2.5 py-2 font-mono text-xs transition-all duration-300 ${
                    isAct ? POLY_ACCENT[accent] : 'border-slate-200 bg-white text-slate-800'
                  }`}
                >
                  <div className="text-center text-sm font-bold text-slate-900">
                    {n.coeff}x^{n.exp}
                  </div>
                  <div className="mt-1 flex justify-between gap-2 text-[10px] text-slate-400">
                    <span>← {n.prevId > 0 ? `#${n.prevId}` : 'NULL'}</span>
                    <span>{n.nextId > 0 ? `#${n.nextId}` : 'NULL'} →</span>
                  </div>
                </div>
                {idx < nodes.length - 1 && <span className="font-mono text-sm text-slate-400">⇄</span>}
              </React.Fragment>
            );
          })
        )}
      </div>
    </div>
  );

  const handleSelectPreset = (id: string) => {
    setActivePreset(id);
    if (id === 'sll_head') {
      setSubTab('sll');
      setSllOpsList(['IB 5']);
      runSll(['IB 5'], false);
    } else if (id === 'sll_mid') {
      setSubTab('sll');
      setSllOpsList(['IP 25 2']);
      runSll(['IP 25 2'], false);
    } else if (id === 'sll_del_head') {
      setSubTab('sll');
      setSllOpsList(['DB']);
      runSll(['DB'], false);
    } else if (id === 'sll_del_mid') {
      setSubTab('sll');
      setSllOpsList(['DV 30']);
      runSll(['DV 30'], false);
    } else if (id === 'poly_eval') {
      const t1: Term[] = [{ coeff: 3, exp: 2 }, { coeff: 2, exp: 1 }, { coeff: 5, exp: 0 }];
      setSubTab('poly');
      setPolyMode('eval');
      setP1Terms(t1);
      setPolyX(2);
      runPoly('eval', t1, p2Terms, 2);
    } else if (id === 'poly_add') {
      const t1: Term[] = [{ coeff: 3, exp: 2 }, { coeff: 2, exp: 1 }, { coeff: 5, exp: 0 }];
      const t2: Term[] = [{ coeff: 1, exp: 2 }, { coeff: -2, exp: 1 }, { coeff: 4, exp: 0 }];
      setSubTab('poly');
      setPolyMode('add');
      setP1Terms(t1);
      setP2Terms(t2);
      setPolyX(2);
      runPoly('add', t1, t2, 2);
    }
  };

  return (
    <div className="space-y-2.5">
      <QuickPresetsBar presets={CO2_PRESETS} activeId={activePreset} onSelect={handleSelectPreset} />
      <div className="flex flex-wrap gap-1.5">
        <button
          onClick={() => setSubTab('sll')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'sll'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <Link2 className="h-4 w-4" />
          Singly Linked List
        </button>
        <button
          onClick={() => setSubTab('poly')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'poly'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <Sigma className="h-4 w-4" />
          DLL Polynomials
        </button>
      </div>

      <ConceptBanner conceptKey={subTab} />

      {/* Controls */}
      <div className="rounded-lg border border-slate-200 bg-white p-3 shadow-2xs space-y-2">
        {subTab === 'sll' ? (
          <div className="flex flex-wrap items-end gap-2.5">
            <div>
              <label className="block text-xs font-medium text-slate-600 mb-1">Value</label>
              <input
                type="number"
                value={valInput}
                onChange={(e) => setValInput(Number(e.target.value))}
                className="w-20 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
              />
            </div>
            <div>
              <label className="block text-xs font-medium text-slate-600 mb-1">Pos</label>
              <input
                type="number"
                min={0}
                value={posInput}
                onChange={(e) => setPosInput(Math.max(0, Number(e.target.value)))}
                className="w-16 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
              />
            </div>

            <div className="flex flex-wrap gap-1.5">
              <button onClick={() => triggerSllOp(`IB ${valInput}`)} className="rounded-lg bg-blue-600 px-2.5 py-2 text-xs font-semibold text-white hover:bg-blue-700">+ Head</button>
              <button onClick={() => triggerSllOp(`IE ${valInput}`)} className="rounded-lg bg-blue-600 px-2.5 py-2 text-xs font-semibold text-white hover:bg-blue-700">+ Tail</button>
              <button onClick={() => triggerSllOp(`IP ${valInput} ${posInput}`)} className="rounded-lg border border-blue-200 bg-blue-50 px-2.5 py-2 text-xs font-semibold text-blue-700 hover:bg-blue-100">+ Pos {posInput}</button>
              <button onClick={() => triggerSllOp('DB')} className="rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-700 hover:bg-slate-50">− Head</button>
              <button onClick={() => triggerSllOp('DE')} className="rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-700 hover:bg-slate-50">− Tail</button>
              <button onClick={() => triggerSllOp(`DV ${valInput}`)} className="rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-700 hover:bg-slate-50">Delete {valInput}</button>
              <button onClick={() => triggerSllOp(`SEARCH ${valInput}`)} className="rounded-lg border border-emerald-300 bg-emerald-50 px-2.5 py-2 text-xs font-semibold text-emerald-800 hover:bg-emerald-100">Search</button>
              <button
                onClick={() => {
                  setSllOpsList([]);
                  runSll([], false);
                }}
                className="flex items-center gap-1 rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs text-slate-600 hover:bg-slate-50"
              >
                <RotateCcw className="h-3.5 w-3.5" />
                Reset
              </button>
            </div>
          </div>
        ) : (
          <div className="space-y-3">
            <div className="flex flex-wrap items-end justify-between gap-2.5">
              <div className="flex flex-wrap items-end gap-2.5">
                <div>
                  <label className="block text-xs font-medium text-slate-600 mb-1">Operation</label>
                  <select
                    value={polyMode}
                    onChange={(e) => {
                      const m = e.target.value as typeof polyMode;
                      setPolyMode(m);
                      runPoly(m, p1Terms, p2Terms, polyX);
                    }}
                    className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-medium text-slate-800"
                  >
                    <option value="add">Add Polynomials (P1 + P2)</option>
                    <option value="eval">Evaluate P1(x)</option>
                    <option value="traverse">Forward &amp; Backward Traversal</option>
                  </select>
                </div>
                <div>
                  <label className="block text-xs font-medium text-slate-600 mb-1">x</label>
                  <input
                    type="number"
                    value={polyX}
                    onChange={(e) => setPolyX(Number(e.target.value))}
                    className="w-16 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
                  />
                </div>
              </div>
              <button
                onClick={() => runPoly()}
                disabled={loading}
                className="rounded-lg bg-blue-600 px-3.5 py-2 text-xs font-semibold text-white hover:bg-blue-700"
              >
                Compute
              </button>
            </div>

            <div className="grid grid-cols-1 md:grid-cols-2 gap-2.5 pt-2 border-t border-slate-100">
              <div className="rounded-lg bg-slate-50 border border-slate-200 p-2">
                <div className="text-[11px] font-semibold text-slate-600 mb-1">P1 Terms</div>
                <div className="flex flex-wrap gap-1">
                  {p1Terms.map((t, i) => (
                    <span key={i} className="inline-flex items-center gap-1 rounded bg-white border border-slate-200 px-2 py-0.5 font-mono text-xs">
                      {t.coeff}x^{t.exp}
                      <button onClick={() => setP1Terms(p1Terms.filter((_, k) => k !== i))} className="text-slate-400 hover:text-rose-600"><X className="h-3 w-3" /></button>
                    </span>
                  ))}
                </div>
              </div>
              {polyMode === 'add' && (
                <div className="rounded-lg bg-slate-50 border border-slate-200 p-2">
                  <div className="text-[11px] font-semibold text-slate-600 mb-1">P2 Terms</div>
                  <div className="flex flex-wrap gap-1">
                    {p2Terms.map((t, i) => (
                      <span key={i} className="inline-flex items-center gap-1 rounded bg-white border border-slate-200 px-2 py-0.5 font-mono text-xs">
                        {t.coeff}x^{t.exp}
                        <button onClick={() => setP2Terms(p2Terms.filter((_, k) => k !== i))} className="text-slate-400 hover:text-rose-600"><X className="h-3 w-3" /></button>
                      </span>
                    ))}
                  </div>
                </div>
              )}
            </div>

            <div className="flex flex-wrap items-center gap-2 text-xs">
              <span className="text-slate-500">Add Term:</span>
              {polyMode === 'add' && (
                <select value={newTerm.target} onChange={(e) => setNewTerm({ ...newTerm, target: e.target.value as 'p1' | 'p2' })} className="rounded border border-slate-300 px-2 py-1 text-xs">
                  <option value="p1">P1</option>
                  <option value="p2">P2</option>
                </select>
              )}
              <input type="number" value={newTerm.coeff} onChange={(e) => setNewTerm({ ...newTerm, coeff: Number(e.target.value) })} className="w-14 rounded border border-slate-300 px-2 py-1 font-mono text-xs" />
              <span className="font-mono text-slate-500">x^</span>
              <input type="number" min={0} value={newTerm.exp} onChange={(e) => setNewTerm({ ...newTerm, exp: Math.max(0, Number(e.target.value)) })} className="w-12 rounded border border-slate-300 px-2 py-1 font-mono text-xs" />
              <button
                onClick={() => {
                  const t = { coeff: newTerm.coeff, exp: newTerm.exp };
                  if (newTerm.target === 'p1' || polyMode !== 'add') setP1Terms([...p1Terms, t]);
                  else setP2Terms([...p2Terms, t]);
                }}
                className="flex items-center gap-1 rounded border border-slate-300 bg-white px-2 py-1 text-xs font-medium text-slate-700 hover:bg-slate-50"
              >
                <Plus className="h-3 w-3" /> Add
              </button>
            </div>
          </div>
        )}
      </div>

      {error && (
        <div className="rounded-lg border border-rose-200 bg-rose-50 p-3 text-xs text-rose-700">{error}</div>
      )}

      <NarrationBanner
        stepNumber={pb.stepIdx + 1}
        totalSteps={totalSteps}
        operationTag={activeStep?.operation_tag || activeStep?.action}
        explanation={activeStep?.explanation || activeStep?.message}
        lineNumber={activeStep?.line_number || activeStep?.line}
        predictPaused={pb.predictPaused}
        predictPrompt={
          subTab === 'sll'
            ? 'Click the node you expect curr/head to visit or modify next, or reveal the next C step.'
            : 'Predict which polynomial term is processed next, then click Reveal Next Step.'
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

      {subTab === 'sll' && curSll && (
        <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs space-y-3">
          <div className="flex flex-wrap items-center justify-between gap-2 text-xs">
            <span className="rounded-md bg-blue-50 px-2.5 py-1 font-mono text-blue-800 border border-blue-200">
              HEAD → {curSll.pointers.head}
            </span>
            {curSll.rewire && (
              <span className="rounded-md bg-amber-50 px-2.5 py-1 font-mono text-amber-800 border border-amber-200">
                {curSll.rewire}
              </span>
            )}
          </div>

          <div className="flex flex-wrap items-center gap-2.5 py-3 overflow-x-auto">
            {curSll.nodes.length === 0 ? (
              <div className="rounded-lg border border-dashed border-slate-300 px-5 py-3 font-mono text-sm text-slate-400">
                head = NULL
              </div>
            ) : (
              curSll.nodes.map((node, i) => {
                const isCurr = node.id === curSll.pointers.currId;
                const isPrev = node.id === curSll.pointers.prevId;
                const isHl = node.id === curSll.pointers.highlightId;
                const isFreeStep = curSll.operation_tag === 'FREE';
                return (
                  <React.Fragment key={node.id}>
                    <button
                      type="button"
                      onClick={() => {
                        if (!pb.predictPaused || !sllTrace) return;
                        const nextS = sllTrace.steps[pb.stepIdx + 1];
                        const targetId = nextS?.pointers.highlightId > 0 ? nextS.pointers.highlightId : nextS?.pointers.currId;
                        const ok = targetId === node.id;
                        pb.submitPrediction(
                          ok,
                          ok ? `Correct! Node (${node.data}) is touched next.` : `C moves to node #${targetId} next.`
                        );
                      }}
                      className={`flex flex-col items-center text-left transition-all duration-300 ${
                        pb.predictPaused ? 'cursor-pointer hover:scale-105' : 'cursor-default'
                      }`}
                    >
                      <div className="mb-1 flex gap-1 min-h-[18px]">
                        {i === 0 && <span className="rounded bg-blue-600 px-1.5 py-0.5 text-[9px] font-bold text-white">HEAD</span>}
                        {isCurr && <span className="rounded bg-amber-500 px-1.5 py-0.5 text-[9px] font-bold text-white">CURR</span>}
                        {isPrev && <span className="rounded bg-indigo-500 px-1.5 py-0.5 text-[9px] font-bold text-white">PREV</span>}
                      </div>

                      <div
                        className={`rounded-xl border overflow-hidden transition-all ${
                          isHl
                            ? isFreeStep
                              ? 'border-rose-500 bg-rose-50 shadow-sm scale-105'
                              : curSll.operation_tag === 'FOUND'
                              ? 'border-emerald-500 bg-emerald-50 shadow-sm scale-105'
                              : 'border-blue-500 bg-blue-50 shadow-sm scale-105'
                            : isCurr
                            ? 'border-amber-400 bg-amber-50/50'
                            : 'border-slate-300 bg-white'
                        }`}
                      >
                        <div className="flex divide-x divide-slate-200 font-mono">
                          <div className="px-3.5 py-2 text-center">
                            <div className="text-[9px] text-slate-400 uppercase">Data</div>
                            <div className="text-sm font-bold text-slate-900">{node.data}</div>
                          </div>
                          <div className="px-2.5 py-2 text-center bg-slate-50/70">
                            <div className="text-[9px] text-slate-400 uppercase">Next</div>
                            <div className="text-[10px] text-blue-700 mt-0.5">
                              {node.nextId > 0 ? node.nextAddr : 'NULL'}
                            </div>
                          </div>
                        </div>
                        <div className="bg-slate-50 border-t border-slate-200 px-2.5 py-0.5 text-center font-mono text-[9px] text-slate-400">
                          {node.addr}
                        </div>
                      </div>
                    </button>
                    <ArrowRight className="h-4 w-4 text-slate-400 shrink-0 mt-5" />
                  </React.Fragment>
                );
              })
            )}
            {curSll.nodes.length > 0 && (
              <div className="mt-5 rounded-lg border border-slate-300 bg-slate-100 px-2.5 py-1.5 font-mono text-xs font-semibold text-slate-500">
                NULL
              </div>
            )}
          </div>
        </div>
      )}

      {subTab === 'poly' && polyTrace && curPoly && (
        <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs space-y-3">
          {renderPolyRow(`P1(x) = ${polyTrace.poly1Text}`, curPoly.poly1, curPoly.activeIds.p1, 'blue')}
          {polyMode === 'add' &&
            renderPolyRow(`P2(x) = ${polyTrace.poly2Text}`, curPoly.poly2, curPoly.activeIds.p2, 'amber')}
          {renderPolyRow(
            polyMode === 'add'
              ? `Result R(x) = ${polyTrace.resultText}   (R(${polyTrace.x}) = ${polyTrace.evalResult})`
              : `Result (${polyTrace.poly1Text})   (P1(${polyTrace.x}) = ${polyTrace.evalResult})`,
            curPoly.result,
            curPoly.activeIds.res,
            'emerald'
          )}
        </div>
      )}
    </div>
  );
};
