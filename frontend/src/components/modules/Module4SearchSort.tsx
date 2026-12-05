import React, { useCallback, useEffect, useState } from 'react';
import { BarChart3, Search, Shuffle, TrendingUp } from 'lucide-react';
import { runCModule } from '../../api/client';
import type { BenchmarkTrace, InspectorPayload, SearchTrace, SortTrace } from '../../types/trace';
import { PlaybackControls } from '../PlaybackControls';
import { ConceptBanner } from '../ConceptBanner';
import { NarrationBanner } from '../NarrationBanner';
import { StateLegend } from '../StateLegend';
import { QuickPresetsBar, type StudentPreset } from '../QuickPresetsBar';
import { usePredictPlayback } from '../../hooks/usePredictPlayback';

const CO4_PRESETS: StudentPreset[] = [
  { id: 'sort_quick', label: 'Trace [25, 10, 40, 15, 30] (Quick)' },
  { id: 'sort_bubble', label: 'Trace [25, 10, 40, 15, 30] (Bubble)' },
  { id: 'sort_insertion', label: 'Trace [25, 10, 40, 15, 30] (Insertion)' },
  { id: 'search_binary', label: 'Binary Search: Find 30 in 5 items' },
  { id: 'search_worst', label: 'Linear Search: Worst Case (Not Found)' },
  { id: 'bench_random', label: 'Benchmark Lab: N=100..10,000' }
];

interface Props {
  onTelemetryUpdate: (payload: InspectorPayload) => void;
}

type SubTab = 'search' | 'sort' | 'benchmark';
type AlgoKey = 'Bubble' | 'Selection' | 'Insertion' | 'Merge' | 'Quick';

const ALGO_COLORS: Record<AlgoKey, string> = {
  Bubble: '#e11d48',
  Selection: '#d97706',
  Insertion: '#7c3aed',
  Merge: '#059669',
  Quick: '#2563eb'
};

export const Module4SearchSort: React.FC<Props> = ({ onTelemetryUpdate }) => {
  const [subTab, setSubTab] = useState<SubTab>('sort');
  const [activePreset, setActivePreset] = useState<string>('sort_quick');
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState<string | null>(null);

  const [searchAlgo, setSearchAlgo] = useState<'linear' | 'sentinel' | 'binary' | 'fibonacci'>('binary');
  const [searchCase, setSearchCase] = useState<'custom' | 'best' | 'average' | 'worst'>('custom');
  const [searchArr, setSearchArr] = useState('4, 9, 15, 22, 31, 44, 57, 63, 78, 91');
  const [searchTarget, setSearchTarget] = useState(44);
  const [searchTrace, setSearchTrace] = useState<SearchTrace | null>(null);

  const [sortAlgo, setSortAlgo] = useState<'bubble' | 'selection' | 'insertion' | 'merge' | 'quick'>('quick');
  const [sortArr, setSortArr] = useState('25, 10, 40, 15, 30');
  const [sortTrace, setSortTrace] = useState<SortTrace | null>(null);

  const [benchOrder, setBenchOrder] = useState<'random' | 'sorted' | 'reverse'>('random');
  const [benchMetric, setBenchMetric] = useState<'time_us' | 'comparisons' | 'swaps'>('time_us');
  const [benchTrace, setBenchTrace] = useState<BenchmarkTrace | null>(null);

  const totalSteps =
    subTab === 'search'
      ? searchTrace?.steps.length || 0
      : subTab === 'sort'
      ? sortTrace?.steps.length || 0
      : 0;

  const getStepTag = useCallback(
    (idx: number) =>
      subTab === 'search' ? searchTrace?.steps[idx]?.operation_tag : sortTrace?.steps[idx]?.operation_tag,
    [subTab, searchTrace, sortTrace]
  );

  const pb = usePredictPlayback(totalSteps, getStepTag);

  const execute = useCallback(async () => {
    setLoading(true);
    setError(null);
    pb.reset();
    try {
      if (subTab === 'search') {
        const res = await runCModule<SearchTrace>('co4_search_sort', 'search', {
          algo: searchAlgo,
          case: searchCase,
          array: searchArr,
          target: searchTarget
        });
        setSearchTrace(res);
      } else if (subTab === 'sort') {
        const res = await runCModule<SortTrace>('co4_search_sort', 'sort', {
          algo: sortAlgo,
          array: sortArr
        });
        setSortTrace(res);
      } else {
        const res = await runCModule<BenchmarkTrace>('co4_search_sort', 'benchmark', {
          order: benchOrder,
          sizes: '100,500,1000,5000,10000'
        });
        setBenchTrace(res);
      }
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Execution failed');
    } finally {
      setLoading(false);
    }
  }, [subTab, searchAlgo, searchCase, searchArr, searchTarget, sortAlgo, sortArr, benchOrder]);

  useEffect(() => {
    execute();
  }, [subTab, searchAlgo, searchCase, sortAlgo, benchOrder]);

  useEffect(() => {
    const idx = pb.stepIdx;
    if (subTab === 'search' && searchTrace && searchTrace.steps[idx]) {
      const s = searchTrace.steps[idx];
      const prev = idx > 0 ? searchTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: 'search',
        activeAlgo: s.algo,
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || {
          current: s.current,
          low: s.low,
          mid: s.mid,
          high: s.high,
          comparisons: s.comparisons
        },
        prevVariables: prev?.variables,
        timeUs: searchTrace.time_us,
        clockMs: searchTrace.clock_ms
      });
    } else if (subTab === 'sort' && sortTrace && sortTrace.steps[idx]) {
      const s = sortTrace.steps[idx];
      const prev = idx > 0 ? sortTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: 'sort',
        activeAlgo: s.algo,
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || {
          comparisons: s.comparisons,
          swaps: s.swaps,
          rangeLow: s.rangeLow,
          rangeHigh: s.rangeHigh,
          pivot: s.pivot
        },
        prevVariables: prev?.variables,
        timeUs: sortTrace.time_us,
        clockMs: sortTrace.clock_ms
      });
    } else if (subTab === 'benchmark' && benchTrace) {
      onTelemetryUpdate({
        activeOp: 'benchmark',
        operationTag: 'BENCHMARK',
        explanation: `Executed 5 C11 sorting algorithms on ${benchTrace.order} arrays (N = 100..10,000).`,
        variables: {
          order: benchTrace.order,
          sizes: '100..10000',
          total_time_ms: Number((benchTrace.total_time_us / 1000).toFixed(2))
        },
        timeUs: benchTrace.total_time_us,
        clockMs: benchTrace.total_clock_ms
      });
    }
  }, [subTab, pb.stepIdx, searchTrace, sortTrace, benchTrace, onTelemetryUpdate]);

  const randomizeSortArray = () => {
    const arr = Array.from({ length: 10 }, () => Math.floor(Math.random() * 88) + 6);
    setSortArr(arr.join(', '));
  };

  const curSearch = searchTrace?.steps[pb.stepIdx];
  const curSort = sortTrace?.steps[pb.stepIdx];
  const activeStep = subTab === 'search' ? curSearch : curSort;
  const maxSortVal = curSort ? Math.max(1, ...curSort.array) : 100;

  const algos: AlgoKey[] = ['Bubble', 'Selection', 'Insertion', 'Merge', 'Quick'];
  const chartW = 640;
  const chartH = 250;
  const padL = 62;
  const padR = 24;
  const padT = 20;
  const padB = 34;
  const plotW = chartW - padL - padR;
  const plotH = chartH - padT - padB;

  let maxBenchY = 1;
  if (benchTrace) {
    benchTrace.results.forEach((r) => {
      algos.forEach((a) => {
        const v = r.algorithms[a][benchMetric];
        if (v > maxBenchY) maxBenchY = v;
      });
    });
  }

  const handleSelectPreset = (id: string) => {
    setActivePreset(id);
    if (id === 'sort_quick' || id === 'sort_bubble' || id === 'sort_insertion') {
      const algo = id === 'sort_quick' ? 'quick' : id === 'sort_bubble' ? 'bubble' : 'insertion';
      setSubTab('sort');
      setSortAlgo(algo);
      setSortArr('25, 10, 40, 15, 30');
    } else if (id === 'search_binary') {
      setSubTab('search');
      setSearchAlgo('binary');
      setSearchCase('custom');
      setSearchArr('10, 15, 25, 30, 40');
      setSearchTarget(30);
    } else if (id === 'search_worst') {
      setSubTab('search');
      setSearchAlgo('linear');
      setSearchCase('worst');
      setSearchArr('10, 15, 25, 30, 40');
    } else if (id === 'bench_random') {
      setSubTab('benchmark');
      setBenchOrder('random');
    }
  };

  return (
    <div className="space-y-2.5">
      <QuickPresetsBar presets={CO4_PRESETS} activeId={activePreset} onSelect={handleSelectPreset} />
      <div className="flex flex-wrap gap-1.5">
        <button
          onClick={() => setSubTab('sort')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'sort'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <BarChart3 className="h-4 w-4" />
          Sorting
        </button>
        <button
          onClick={() => setSubTab('search')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'search'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <Search className="h-4 w-4" />
          Searching
        </button>
        <button
          onClick={() => setSubTab('benchmark')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'benchmark'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <TrendingUp className="h-4 w-4" />
          Benchmark Lab
        </button>
      </div>

      <ConceptBanner conceptKey={subTab} />

      {/* Controls */}
      <div className="rounded-lg border border-slate-200 bg-white p-3 shadow-2xs">
        {subTab === 'search' && (
          <div className="grid grid-cols-1 md:grid-cols-12 gap-2.5 items-end">
            <div className="md:col-span-3">
              <label className="block text-xs font-medium text-slate-600 mb-1">Algorithm</label>
              <select
                value={searchAlgo}
                onChange={(e) => setSearchAlgo(e.target.value as typeof searchAlgo)}
                className="w-full rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-800"
              >
                <option value="linear">Linear Search</option>
                <option value="sentinel">Sentinel Linear</option>
                <option value="binary">Binary Search</option>
                <option value="fibonacci">Fibonacci Search</option>
              </select>
            </div>
            <div className="md:col-span-2">
              <label className="block text-xs font-medium text-slate-600 mb-1">Case</label>
              <select
                value={searchCase}
                onChange={(e) => setSearchCase(e.target.value as typeof searchCase)}
                className="w-full rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-800"
              >
                <option value="custom">Custom</option>
                <option value="best">Best</option>
                <option value="average">Average</option>
                <option value="worst">Worst</option>
              </select>
            </div>
            <div className="md:col-span-4">
              <label className="block text-xs font-medium text-slate-600 mb-1">Numbers</label>
              <input
                type="text"
                value={searchArr}
                onChange={(e) => setSearchArr(e.target.value)}
                className="w-full rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
              />
            </div>
            <div className="md:col-span-1">
              <label className="block text-xs font-medium text-slate-600 mb-1">Key</label>
              <input
                type="number"
                value={searchTarget}
                disabled={searchCase !== 'custom'}
                onChange={(e) => setSearchTarget(Number(e.target.value))}
                className="w-full rounded-lg border border-slate-300 px-2 py-2 font-mono text-xs text-slate-800 disabled:bg-slate-100"
              />
            </div>
            <div className="md:col-span-2">
              <button onClick={execute} disabled={loading} className="w-full rounded-lg bg-blue-600 px-3 py-2 text-xs font-semibold text-white hover:bg-blue-700">
                Search
              </button>
            </div>
          </div>
        )}

        {subTab === 'sort' && (
          <div className="grid grid-cols-1 md:grid-cols-12 gap-2.5 items-end">
            <div className="md:col-span-3">
              <label className="block text-xs font-medium text-slate-600 mb-1">Algorithm</label>
              <select
                value={sortAlgo}
                onChange={(e) => setSortAlgo(e.target.value as typeof sortAlgo)}
                className="w-full rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-800"
              >
                <option value="bubble">Bubble Sort</option>
                <option value="selection">Selection Sort</option>
                <option value="insertion">Insertion Sort</option>
                <option value="merge">Merge Sort</option>
                <option value="quick">Quick Sort</option>
              </select>
            </div>
            <div className="md:col-span-5">
              <label className="block text-xs font-medium text-slate-600 mb-1">Numbers</label>
              <input
                type="text"
                value={sortArr}
                onChange={(e) => setSortArr(e.target.value)}
                className="w-full rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
              />
            </div>
            <div className="md:col-span-2">
              <button onClick={randomizeSortArray} className="w-full flex items-center justify-center gap-1 rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-700 hover:bg-slate-50">
                <Shuffle className="h-3.5 w-3.5" /> Shuffle
              </button>
            </div>
            <div className="md:col-span-2">
              <button onClick={execute} disabled={loading} className="w-full rounded-lg bg-blue-600 px-3 py-2 text-xs font-semibold text-white hover:bg-blue-700">
                Sort
              </button>
            </div>
          </div>
        )}

        {subTab === 'benchmark' && (
          <div className="grid grid-cols-1 md:grid-cols-12 gap-2.5 items-end">
            <div className="md:col-span-4">
              <label className="block text-xs font-medium text-slate-600 mb-1">Order</label>
              <select value={benchOrder} onChange={(e) => setBenchOrder(e.target.value as typeof benchOrder)} className="w-full rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-800">
                <option value="random">Random Order</option>
                <option value="sorted">Already Sorted</option>
                <option value="reverse">Reverse Order</option>
              </select>
            </div>
            <div className="md:col-span-5">
              <label className="block text-xs font-medium text-slate-600 mb-1">Metric</label>
              <select value={benchMetric} onChange={(e) => setBenchMetric(e.target.value as typeof benchMetric)} className="w-full rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-800">
                <option value="time_us">Time (µs)</option>
                <option value="comparisons">Comparisons</option>
                <option value="swaps">Swaps</option>
              </select>
            </div>
            <div className="md:col-span-3">
              <button onClick={execute} disabled={loading} className="w-full rounded-lg bg-blue-600 px-3 py-2 text-xs font-semibold text-white hover:bg-blue-700 disabled:opacity-50">
                {loading ? 'Running...' : 'Run C Benchmark'}
              </button>
            </div>
          </div>
        )}
      </div>

      {error && (
        <div className="rounded-lg border border-rose-200 bg-rose-50 p-3 text-xs text-rose-700">{error}</div>
      )}

      {subTab !== 'benchmark' && (
        <>
          <NarrationBanner
            stepNumber={pb.stepIdx + 1}
            totalSteps={totalSteps}
            operationTag={activeStep?.operation_tag || activeStep?.action}
            explanation={activeStep?.explanation || activeStep?.message}
            lineNumber={activeStep?.line_number || activeStep?.line}
            predictPaused={pb.predictPaused}
            predictPrompt={
              subTab === 'search'
                ? 'Click the array box you expect C to check next, or reveal the next step.'
                : 'Click one of the bars you expect C to compare or swap next, or reveal the next step.'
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
        </>
      )}

      {subTab === 'search' && searchTrace && curSearch && (
        <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs space-y-3">
          <div className="flex flex-wrap items-center justify-between gap-2 text-xs">
            <span className="text-slate-700">
              Target: <strong className="font-mono text-blue-700">{searchTrace.target}</strong>
            </span>
            <span className="rounded bg-amber-50 px-2 py-0.5 font-mono font-semibold text-amber-800 border border-amber-200">
              Comparisons: {curSearch.comparisons}
            </span>
          </div>

          <div className="flex flex-wrap gap-2 py-2">
            {curSearch.array.map((val, idx) => {
              const isFound = idx === curSearch.foundIndex;
              const isMid = idx === curSearch.mid;
              const isCur = idx === curSearch.current;
              const inWindow =
                curSearch.low >= 0 && curSearch.high >= 0
                  ? idx >= curSearch.low && idx <= curSearch.high
                  : true;
              return (
                <button
                  key={idx}
                  type="button"
                  onClick={() => {
                    if (!pb.predictPaused || !searchTrace) return;
                    const nextS = searchTrace.steps[pb.stepIdx + 1];
                    const nextTargetIdx = nextS?.current >= 0 ? nextS.current : nextS?.mid;
                    const ok = nextTargetIdx === idx;
                    pb.submitPrediction(
                      ok,
                      ok ? `Correct! C checks index [${idx}] next.` : `C checks index [${nextTargetIdx}] next.`
                    );
                  }}
                  className={`flex flex-col items-center rounded-xl border px-3 py-2 min-w-[52px] transition-all duration-300 ${
                    isFound
                      ? 'border-emerald-500 bg-emerald-50 scale-110 shadow-xs'
                      : isCur || isMid
                      ? 'border-amber-400 bg-amber-50 scale-105'
                      : inWindow
                      ? 'border-slate-300 bg-white'
                      : 'border-slate-200 bg-slate-100 opacity-45'
                  } ${pb.predictPaused ? 'cursor-pointer hover:ring-2 hover:ring-indigo-300' : 'cursor-default'}`}
                >
                  <span className="font-mono text-[10px] text-slate-400">[{idx}]</span>
                  <span className="font-mono text-base font-bold text-slate-900">{val}</span>
                  <div className="mt-1 flex gap-1 min-h-[14px] font-mono text-[9.5px] font-bold">
                    {idx === curSearch.low && <span className="rounded bg-blue-100 px-1 text-blue-700">L</span>}
                    {idx === curSearch.mid && <span className="rounded bg-amber-200 px-1 text-amber-900">M</span>}
                    {idx === curSearch.high && <span className="rounded bg-indigo-100 px-1 text-indigo-700">H</span>}
                    {isCur && curSearch.mid !== idx && <span className="rounded bg-amber-200 px-1 text-amber-900">i</span>}
                  </div>
                </button>
              );
            })}
          </div>
        </div>
      )}

      {subTab === 'sort' && sortTrace && curSort && (
        <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs space-y-3">
          <div className="flex items-end justify-center gap-2 h-[175px] rounded-lg border border-slate-200 bg-slate-50 px-3 pt-6 pb-2.5">
            {curSort.array.map((val, idx) => {
              const isSwap = idx === curSort.swapA || idx === curSort.swapB;
              const isCmp = idx === curSort.compareA || idx === curSort.compareB;
              const isPivot = idx === curSort.pivot;
              const isSorted = curSort.sorted[idx] === 1;
              const hPct = Math.max(12, (val / maxSortVal) * 100);
              let barCls = 'bg-slate-400 border-slate-500';
              if (isSwap) barCls = 'bg-rose-500 border-rose-600';
              else if (isPivot) barCls = 'bg-blue-600 border-blue-700';
              else if (isCmp) barCls = 'bg-amber-400 border-amber-500';
              else if (isSorted) barCls = 'bg-emerald-500 border-emerald-600';

              return (
                <button
                  key={idx}
                  type="button"
                  onClick={() => {
                    if (!pb.predictPaused || !sortTrace) return;
                    const nextS = sortTrace.steps[pb.stepIdx + 1];
                    const candidates = [nextS?.swapA, nextS?.swapB, nextS?.compareA, nextS?.compareB, nextS?.pivot].filter((x) => x !== undefined && x >= 0);
                    const ok = candidates.includes(idx);
                    pb.submitPrediction(
                      ok,
                      ok ? `Spot on! Index [${idx}] (${val}) is involved next.` : `C operates on index [${candidates.join(', ')}] next.`
                    );
                  }}
                  className={`flex flex-1 max-w-[44px] h-full flex-col items-center justify-end gap-1 ${
                    pb.predictPaused ? 'cursor-pointer hover:opacity-85' : 'cursor-default'
                  }`}
                >
                  <span className="font-mono text-[11px] font-bold text-slate-700">{val}</span>
                  <div style={{ height: `${hPct}%` }} className={`w-full rounded-t-md border transition-all duration-150 ${barCls}`} />
                  <span className="font-mono text-[10px] text-slate-500">
                    {isPivot ? 'PIV' : idx}
                  </span>
                </button>
              );
            })}
          </div>
        </div>
      )}

      {subTab === 'benchmark' && benchTrace && (
        <div className="space-y-4">
          <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs space-y-3">
            <div className="flex flex-wrap items-center justify-between gap-2">
              <h4 className="text-xs font-semibold uppercase tracking-wider text-slate-600">
                Scaling Chart ({benchTrace.order.toUpperCase()})
              </h4>
              <div className="flex flex-wrap gap-2.5 text-xs">
                {algos.map((a) => (
                  <span key={a} className="flex items-center gap-1 font-medium text-slate-700">
                    <span className="h-2.5 w-2.5 rounded-full" style={{ backgroundColor: ALGO_COLORS[a] }} />
                    {a}
                  </span>
                ))}
              </div>
            </div>

            <svg viewBox={`0 0 ${chartW} ${chartH}`} className="w-full h-auto rounded-lg bg-slate-50 border border-slate-200">
              {[0, 0.25, 0.5, 0.75, 1].map((frac) => {
                const y = padT + plotH * (1 - frac);
                const val = maxBenchY * frac;
                return (
                  <g key={frac}>
                    <line x1={padL} y1={y} x2={chartW - padR} y2={y} stroke="#e2e8f0" strokeDasharray="3 3" />
                    <text x={padL - 6} y={y + 3} textAnchor="end" fill="#64748b" className="font-mono text-[9px]">
                      {val >= 1000000 ? `${(val / 1000000).toFixed(1)}M` : val >= 1000 ? `${(val / 1000).toFixed(1)}k` : Math.round(val)}
                    </text>
                  </g>
                );
              })}

              {benchTrace.results.map((r, i) => {
                const x = padL + (benchTrace.results.length > 1 ? (i / (benchTrace.results.length - 1)) * plotW : plotW / 2);
                return (
                  <text key={r.n} x={x} y={chartH - 10} textAnchor="middle" fill="#475569" className="font-mono text-[10px]">
                    N={r.n}
                  </text>
                );
              })}

              {algos.map((a) => {
                const pts = benchTrace.results.map((r, i) => {
                  const x = padL + (benchTrace.results.length > 1 ? (i / (benchTrace.results.length - 1)) * plotW : plotW / 2);
                  const y = padT + plotH * (1 - r.algorithms[a][benchMetric] / maxBenchY);
                  return { x, y, val: r.algorithms[a][benchMetric] };
                });
                const poly = pts.map((p) => `${p.x},${p.y}`).join(' ');
                return (
                  <g key={a}>
                    <polyline fill="none" stroke={ALGO_COLORS[a]} strokeWidth={2.5} points={poly} />
                    {pts.map((p, idx) => (
                      <circle key={idx} cx={p.x} cy={p.y} r={4} fill={ALGO_COLORS[a]}>
                        <title>{`${a} (N=${benchTrace.results[idx].n}): ${p.val}`}</title>
                      </circle>
                    ))}
                  </g>
                );
              })}
            </svg>
          </div>

          <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs overflow-x-auto">
            <table className="w-full text-left font-mono text-xs">
              <thead>
                <tr className="border-b border-slate-200 text-slate-500">
                  <th className="py-1.5 px-2">N</th>
                  <th className="py-1.5 px-2">Algorithm</th>
                  <th className="py-1.5 px-2">Comparisons</th>
                  <th className="py-1.5 px-2">Swaps</th>
                  <th className="py-1.5 px-2">Time (µs)</th>
                  <th className="py-1.5 px-2">clock() ms</th>
                </tr>
              </thead>
              <tbody>
                {benchTrace.results.flatMap((row) =>
                  algos.map((a, idx) => {
                    const st = row.algorithms[a];
                    return (
                      <tr key={`${row.n}-${a}`} className={`border-b border-slate-100 ${idx === 0 ? 'border-t border-slate-200' : ''}`}>
                        <td className="py-1 px-2 text-blue-700 font-semibold">{idx === 0 ? row.n : ''}</td>
                        <td className="py-1 px-2 font-sans font-semibold" style={{ color: ALGO_COLORS[a] }}>{a}</td>
                        <td className="py-1 px-2 text-slate-800">{st.comparisons.toLocaleString()}</td>
                        <td className="py-1 px-2 text-slate-600">{st.swaps.toLocaleString()}</td>
                        <td className="py-1 px-2 text-emerald-700 font-semibold">{st.time_us.toFixed(1)}</td>
                        <td className="py-1 px-2 text-slate-500">{st.clock_ms.toFixed(3)}</td>
                      </tr>
                    );
                  })
                )}
              </tbody>
            </table>
          </div>
        </div>
      )}
    </div>
  );
};
