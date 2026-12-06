import React, { useCallback, useEffect, useState } from 'react';
import { GitBranch, Network, Plus, RotateCcw } from 'lucide-react';
import { runCModule } from '../../api/client';
import type { BstTrace, GraphTrace, InspectorPayload } from '../../types/trace';
import { PlaybackControls } from '../PlaybackControls';
import { ConceptBanner } from '../ConceptBanner';
import { NarrationBanner } from '../NarrationBanner';
import { StateLegend } from '../StateLegend';
import { QuickPresetsBar, type StudentPreset } from '../QuickPresetsBar';
import { usePredictPlayback } from '../../hooks/usePredictPlayback';

const CO3_PRESETS: StudentPreset[] = [
  { id: 'bt_level', label: 'Binary Tree: Level-Order (Assign 5A)' },
  { id: 'bst_leaf', label: 'BST: Delete Leaf (20)' },
  { id: 'bst_one', label: 'BST: Delete 1-Child (20 → 30)' },
  { id: 'bst_two', label: 'BST: Delete 2-Child Root (50)' },
  { id: 'bst_inorder', label: 'BST: Inorder Sorted Traversal' },
  { id: 'campus_bfs', label: 'Campus Map (V0–V4): BFS Levels' },
  { id: 'campus_dijkstra', label: 'Campus Map (V0–V4): Dijkstra Path' }
];

interface Props {
  onTelemetryUpdate: (payload: InspectorPayload) => void;
}

type SubTab = 'bst' | 'graph';

export const Module3TreeGraph: React.FC<Props> = ({ onTelemetryUpdate }) => {
  const [subTab, setSubTab] = useState<SubTab>('bst');
  const [activePreset, setActivePreset] = useState<string>('bst_inorder');
  const [loading, setLoading] = useState(false);
  const [error, setError] = useState<string | null>(null);

  const [treeMode, setTreeMode] = useState<'bst' | 'bt'>('bst');
  const [bstStructureOps, setBstStructureOps] = useState<string[]>([]);
  const [bstVal, setBstVal] = useState(45);
  const [bstTrace, setBstTrace] = useState<BstTrace | null>(null);

  const [graphAlgo, setGraphAlgo] = useState<'bfs' | 'dfs' | 'dijkstra'>('dijkstra');
  const [vertices, setVertices] = useState(6);
  const [directed, setDirected] = useState(false);
  const [startV, setStartV] = useState(0);
  const [edgesInput, setEdgesInput] = useState('0-1:4,0-2:2,1-2:1,1-3:5,2-3:8,2-4:10,3-4:2,3-5:6,4-5:3');
  const [newEdge, setNewEdge] = useState({ u: 0, v: 3, w: 7 });
  const [graphTrace, setGraphTrace] = useState<GraphTrace | null>(null);

  const totalSteps =
    subTab === 'bst' ? bstTrace?.steps.length || 0 : graphTrace?.steps.length || 0;

  const getStepTag = useCallback(
    (idx: number) =>
      subTab === 'bst' ? bstTrace?.steps[idx]?.operation_tag : graphTrace?.steps[idx]?.operation_tag,
    [subTab, bstTrace, graphTrace]
  );

  const pb = usePredictPlayback(totalSteps, getStepTag);

  const runBst = useCallback(async (structOps: string[], activeOp: string, autoPlay = false, modeOverride?: 'bst' | 'bt') => {
    const mode = modeOverride ?? treeMode;
    const initStr = mode === 'bt' ? '10,20,30,40,50' : '50,30,70,20,40,60,80';
    setLoading(true);
    setError(null);
    pb.setIsPlaying(false);
    try {
      const prevSteps = structOps.length > 0 && bstTrace ? bstTrace.steps.length : 0;
      const allOps = [...structOps, activeOp].filter(Boolean).join(',');
      const res = await runCModule<BstTrace>('co3_tree_graph', 'bst', {
        mode,
        init: initStr,
        ops: allOps || 'INORDER'
      });
      setBstTrace(res);
      const startAt = autoPlay && prevSteps > 0 && res.steps.length > prevSteps ? prevSteps : 0;
      pb.setStepIdx(startAt);
      if (autoPlay) pb.setIsPlaying(true);
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Execution failed');
    } finally {
      setLoading(false);
    }
  }, [treeMode, bstTrace]);

  const runGraph = useCallback(async (algo = graphAlgo, vCount = vertices, isDir = directed, st = startV, edges = edgesInput) => {
    setLoading(true);
    setError(null);
    pb.reset();
    try {
      const res = await runCModule<GraphTrace>('co3_tree_graph', 'graph', {
        algo,
        vertices: vCount,
        directed: isDir ? 1 : 0,
        start: st,
        edges
      });
      setGraphTrace(res);
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Execution failed');
    } finally {
      setLoading(false);
    }
  }, [graphAlgo, vertices, directed, startV, edgesInput]);

  useEffect(() => {
    if (subTab === 'bst') runBst(bstStructureOps, 'INORDER', false);
    else runGraph();
  }, [subTab]);

  useEffect(() => {
    const idx = pb.stepIdx;
    if (subTab === 'bst' && bstTrace && bstTrace.steps[idx]) {
      const s = bstTrace.steps[idx];
      const prev = idx > 0 ? bstTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: 'bst',
        activeAlgo: 'bst',
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || {
          rootId: s.rootId,
          activeNodeId: s.activeNodeId,
          mallocCount: s.mallocCount,
          freeCount: s.freeCount
        },
        prevVariables: prev?.variables,
        timeUs: bstTrace.time_us,
        clockMs: bstTrace.clock_ms
      });
    } else if (subTab === 'graph' && graphTrace && graphTrace.steps[idx]) {
      const s = graphTrace.steps[idx];
      const prev = idx > 0 ? graphTrace.steps[idx - 1] : undefined;
      onTelemetryUpdate({
        activeOp: 'graph',
        activeAlgo: s.algo,
        rawAction: s.action,
        lineNumber: s.line_number || s.line,
        operationTag: s.operation_tag || s.action,
        explanation: s.explanation || s.message,
        variables: s.variables || {
          currentVertex: s.currentVertex,
          visitedCount: s.visitOrder.length,
          frontierSize: s.frontier.length
        },
        prevVariables: prev?.variables,
        timeUs: graphTrace.time_us,
        clockMs: graphTrace.clock_ms
      });
    }
  }, [subTab, pb.stepIdx, bstTrace, graphTrace, onTelemetryUpdate]);

  const handleBstMutate = (op: string) => {
    const next = [...bstStructureOps, op];
    setBstStructureOps(next);
    runBst(bstStructureOps, op, true);
  };

  const handleBstTraverseOrSearch = (op: string) => {
    runBst(bstStructureOps, op, true);
  };

  const curBst = bstTrace?.steps[pb.stepIdx];
  const curGraph = graphTrace?.steps[pb.stepIdx];
  const activeStep = subTab === 'bst' ? curBst : curGraph;

  const bstWidth = 640;
  const bstNodeCount = curBst?.nodes.length || 1;
  const maxDepth = curBst ? Math.max(0, ...curBst.nodes.map((n) => n.depth)) : 0;
  const bstHeight = Math.max(240, (maxDepth + 1) * 66 + 38);
  const bstCoords = new Map<number, { x: number; y: number }>();
  if (curBst) {
    curBst.nodes.forEach((n) => {
      const x = ((n.xOrder + 1) / (bstNodeCount + 1)) * (bstWidth - 40) + 20;
      const y = n.depth * 64 + 34;
      bstCoords.set(n.id, { x, y });
    });
  }

  const gSize = 340;
  const gCenter = gSize / 2;
  const gRadius = 118;
  const totalV = graphTrace?.vertices || vertices;
  const gCoords = Array.from({ length: totalV }, (_, i) => {
    const angle = (2 * Math.PI * i) / totalV - Math.PI / 2;
    return {
      x: gCenter + gRadius * Math.cos(angle),
      y: gCenter + gRadius * Math.sin(angle)
    };
  });

  const handleSelectPreset = (id: string) => {
    setActivePreset(id);
    const campusEdges = '0-1:4,0-2:2,1-2:1,1-3:5,2-4:7,3-4:2';
    if (id === 'bt_level') {
      setSubTab('bst');
      setTreeMode('bt');
      setBstStructureOps(['DELETE 20']);
      setBstVal(20);
      runBst([], 'DELETE 20', false, 'bt');
    } else if (id === 'bst_leaf') {
      setSubTab('bst');
      setTreeMode('bst');
      setBstStructureOps(['DELETE 20']);
      runBst([], 'DELETE 20', false, 'bst');
    } else if (id === 'bst_one') {
      setSubTab('bst');
      setTreeMode('bst');
      setBstStructureOps(['DELETE 20', 'DELETE 30']);
      runBst(['DELETE 20'], 'DELETE 30', false, 'bst');
    } else if (id === 'bst_two') {
      setSubTab('bst');
      setTreeMode('bst');
      setBstStructureOps(['DELETE 50']);
      runBst([], 'DELETE 50', false, 'bst');
    } else if (id === 'bst_inorder') {
      setSubTab('bst');
      setTreeMode('bst');
      setBstStructureOps([]);
      runBst([], 'INORDER', false, 'bst');
    } else if (id === 'campus_bfs') {
      setSubTab('graph');
      setGraphAlgo('bfs');
      setVertices(5);
      setDirected(false);
      setStartV(0);
      setEdgesInput(campusEdges);
      runGraph('bfs', 5, false, 0, campusEdges);
    } else if (id === 'campus_dijkstra') {
      setSubTab('graph');
      setGraphAlgo('dijkstra');
      setVertices(5);
      setDirected(false);
      setStartV(0);
      setEdgesInput(campusEdges);
      runGraph('dijkstra', 5, false, 0, campusEdges);
    }
  };

  return (
    <div className="space-y-2.5">
      <QuickPresetsBar presets={CO3_PRESETS} activeId={activePreset} onSelect={handleSelectPreset} />
      <div className="flex flex-wrap gap-1.5">
        <button
          onClick={() => setSubTab('bst')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'bst'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <GitBranch className="h-4 w-4" />
          Binary Search Tree
        </button>
        <button
          onClick={() => setSubTab('graph')}
          className={`flex items-center gap-2 rounded-lg px-3.5 py-2 text-xs font-semibold border transition ${
            subTab === 'graph'
              ? 'bg-blue-600 border-blue-600 text-white shadow-xs'
              : 'bg-white border-slate-200 text-slate-600 hover:bg-slate-50'
          }`}
        >
          <Network className="h-4 w-4" />
          Graphs &amp; Shortest Path
        </button>
      </div>

      <ConceptBanner conceptKey={subTab} />

      {/* Controls */}
      <div className="rounded-lg border border-slate-200 bg-white p-3 shadow-2xs space-y-2">
        {subTab === 'bst' ? (
          <div className="space-y-2.5">
            <div className="flex flex-wrap items-end gap-2">
              <div>
                <label className="block text-xs font-medium text-slate-600 mb-1">Tree Type</label>
                <select
                  value={treeMode}
                  onChange={(e) => {
                    const m = e.target.value as 'bst' | 'bt';
                    setTreeMode(m);
                    setBstStructureOps([]);
                    runBst([], 'LEVELORDER', false, m);
                  }}
                  className="rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-800"
                >
                  <option value="bst">Binary Search Tree (BST)</option>
                  <option value="bt">Binary Tree (Level-Order)</option>
                </select>
              </div>
              <div>
                <label className="block text-xs font-medium text-slate-600 mb-1">Number</label>
                <input
                  type="number"
                  value={bstVal}
                  onChange={(e) => setBstVal(Number(e.target.value))}
                  className="w-20 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
                />
              </div>
              <button onClick={() => handleBstMutate(`INSERT ${bstVal}`)} disabled={loading} className="rounded-lg bg-blue-600 px-3 py-2 text-xs font-semibold text-white hover:bg-blue-700">+ Insert</button>
              <button onClick={() => handleBstMutate(`DELETE ${bstVal}`)} disabled={loading} className="rounded-lg border border-rose-200 bg-rose-50 px-3 py-2 text-xs font-semibold text-rose-700 hover:bg-rose-100">− Delete</button>
              <button onClick={() => handleBstTraverseOrSearch(`SEARCH ${bstVal}`)} disabled={loading} className="rounded-lg border border-emerald-300 bg-emerald-50 px-3 py-2 text-xs font-semibold text-emerald-800 hover:bg-emerald-100">Search</button>
              <button
                onClick={() => {
                  setBstStructureOps([]);
                  runBst([], 'INORDER', false);
                }}
                className="flex items-center gap-1 rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs text-slate-600 hover:bg-slate-50"
              >
                <RotateCcw className="h-3.5 w-3.5" />
                Reset
              </button>
            </div>

            <div className="flex flex-wrap items-center gap-1.5 pt-2 border-t border-slate-100">
              <span className="text-xs font-medium text-slate-500 mr-1">Traversals:</span>
              {[
                { label: 'Inorder', op: 'INORDER' },
                { label: 'Preorder', op: 'PREORDER' },
                { label: 'Postorder', op: 'POSTORDER' },
                { label: 'Level Order', op: 'LEVELORDER' }
              ].map((t) => (
                <button
                  key={t.op}
                  onClick={() => handleBstTraverseOrSearch(t.op)}
                  className="rounded-lg border border-slate-200 bg-slate-50 px-2.5 py-1 text-xs font-medium text-slate-700 hover:border-blue-400 hover:bg-blue-50 transition"
                >
                  {t.label}
                </button>
              ))}
            </div>
          </div>
        ) : (
          <div className="space-y-2.5">
            <div className="flex flex-wrap items-end gap-2.5">
              <div>
                <label className="block text-xs font-medium text-slate-600 mb-1">Algorithm</label>
                <select
                  value={graphAlgo}
                  onChange={(e) => {
                    const a = e.target.value as typeof graphAlgo;
                    setGraphAlgo(a);
                    runGraph(a, vertices, directed, startV, edgesInput);
                  }}
                  className="rounded-lg border border-slate-300 bg-white px-2.5 py-2 text-xs font-medium text-slate-800"
                >
                  <option value="dijkstra">Shortest Path (Dijkstra)</option>
                  <option value="bfs">Breadth-First Search (BFS)</option>
                  <option value="dfs">Depth-First Search (DFS)</option>
                </select>
              </div>

              <div>
                <label className="block text-xs font-medium text-slate-600 mb-1">Start</label>
                <input
                  type="number"
                  min={0}
                  max={vertices - 1}
                  value={startV}
                  onChange={(e) => setStartV(Math.max(0, Math.min(vertices - 1, Number(e.target.value))))}
                  className="w-16 rounded-lg border border-slate-300 px-2.5 py-2 font-mono text-xs text-slate-800"
                />
              </div>

              <div className="flex items-center gap-1.5 pb-2">
                <input
                  id="dirToggle"
                  type="checkbox"
                  checked={directed}
                  onChange={(e) => {
                    const d = e.target.checked;
                    setDirected(d);
                    runGraph(graphAlgo, vertices, d, startV, edgesInput);
                  }}
                  className="accent-blue-600"
                />
                <label htmlFor="dirToggle" className="text-xs font-medium text-slate-700">Directed</label>
              </div>

              <button
                onClick={() => runGraph()}
                disabled={loading}
                className="ml-auto rounded-lg bg-blue-600 px-3.5 py-2 text-xs font-semibold text-white hover:bg-blue-700"
              >
                Run
              </button>
            </div>

            <div className="flex flex-wrap items-center gap-2 pt-2 border-t border-slate-100 text-xs">
              <span className="text-slate-500">Add Edge:</span>
              <input type="number" min={0} max={vertices - 1} value={newEdge.u} onChange={(e) => setNewEdge({ ...newEdge, u: Number(e.target.value) })} className="w-12 rounded border border-slate-300 px-1.5 py-1 font-mono text-xs" />
              <span className="text-slate-400">→</span>
              <input type="number" min={0} max={vertices - 1} value={newEdge.v} onChange={(e) => setNewEdge({ ...newEdge, v: Number(e.target.value) })} className="w-12 rounded border border-slate-300 px-1.5 py-1 font-mono text-xs" />
              <span className="text-slate-400">w:</span>
              <input type="number" min={1} value={newEdge.w} onChange={(e) => setNewEdge({ ...newEdge, w: Math.max(1, Number(e.target.value) || 1) })} className="w-12 rounded border border-slate-300 px-1.5 py-1 font-mono text-xs" />
              <button
                onClick={() => {
                  const updated = `${edgesInput},${newEdge.u}-${newEdge.v}:${newEdge.w}`;
                  setEdgesInput(updated);
                  runGraph(graphAlgo, vertices, directed, startV, updated);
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
          subTab === 'bst'
            ? 'Click the tree node you expect C to visit or inspect next, or reveal the next step.'
            : 'Click the graph vertex you expect C to visit or update next, or reveal the next step.'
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

      {subTab === 'bst' && curBst && (
        <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs space-y-3">
          <div className="flex flex-wrap items-center justify-between gap-2 text-xs">
            <div>
              <span className="text-slate-500 font-medium">Visited: </span>
              <span className="rounded bg-emerald-50 px-2 py-0.5 font-mono font-semibold text-emerald-800 border border-emerald-200">
                {curBst.visitedOrder.join(' → ') || '—'}
              </span>
            </div>
            <div className="font-mono text-slate-600">
              {curBst.auxName}: [{curBst.auxItems.join(', ') || 'empty'}]
            </div>
          </div>

          <div className="overflow-x-auto rounded-lg border border-slate-200 bg-slate-50/70 p-2">
            <svg viewBox={`0 0 ${bstWidth} ${bstHeight}`} className="w-full min-w-[400px] h-auto max-h-[250px]">
              {curBst.nodes.map((n) => {
                const p = bstCoords.get(n.id);
                if (!p) return null;
                return (
                  <React.Fragment key={`edges-${n.id}`}>
                    {n.leftId > 0 && bstCoords.get(n.leftId) && (
                      <line x1={p.x} y1={p.y} x2={bstCoords.get(n.leftId)!.x} y2={bstCoords.get(n.leftId)!.y} stroke="#cbd5e1" strokeWidth={2} />
                    )}
                    {n.rightId > 0 && bstCoords.get(n.rightId) && (
                      <line x1={p.x} y1={p.y} x2={bstCoords.get(n.rightId)!.x} y2={bstCoords.get(n.rightId)!.y} stroke="#cbd5e1" strokeWidth={2} />
                    )}
                  </React.Fragment>
                );
              })}

              {curBst.nodes.map((n) => {
                const p = bstCoords.get(n.id);
                if (!p) return null;
                const isActive = n.id === curBst.activeNodeId;
                const isRoot = n.id === curBst.rootId;
                const isVisited = curBst.visitedOrder.includes(n.data);
                const isDelete = curBst.operation_tag === 'FREE';
                const isCompare = curBst.operation_tag === 'COMPARE';
                const fill = isActive
                  ? isDelete
                    ? '#f43f5e'
                    : isCompare
                    ? '#f59e0b'
                    : '#2563eb'
                  : isVisited
                  ? '#d1fae5'
                  : '#ffffff';
                const stroke = isActive
                  ? isDelete
                    ? '#e11d48'
                    : isCompare
                    ? '#d97706'
                    : '#1d4ed8'
                  : isVisited
                  ? '#10b981'
                  : '#94a3b8';

                return (
                  <g
                    key={n.id}
                    onClick={() => {
                      if (!pb.predictPaused || !bstTrace) return;
                      const nextS = bstTrace.steps[pb.stepIdx + 1];
                      const ok = nextS?.activeNodeId === n.id;
                      const nextNode = nextS?.nodes.find((x) => x.id === nextS.activeNodeId);
                      pb.submitPrediction(
                        ok,
                        ok
                          ? `Correct! Node ${n.data} is next.`
                          : `C visits node ${nextNode?.data ?? 'next'} next.`
                      );
                    }}
                    className={pb.predictPaused ? 'cursor-pointer' : 'cursor-default'}
                  >
                    <circle cx={p.x} cy={p.y} r={19} fill={fill} stroke={stroke} strokeWidth={isActive ? 3 : 2} />
                    <text
                      x={p.x}
                      y={p.y + 4}
                      textAnchor="middle"
                      fill={isActive ? '#ffffff' : '#0f172a'}
                      className="font-mono text-xs font-bold"
                    >
                      {n.data}
                    </text>
                    {isRoot && (
                      <text x={p.x} y={p.y - 24} textAnchor="middle" fill="#2563eb" className="font-mono text-[9px] font-bold">
                        ROOT
                      </text>
                    )}
                  </g>
                );
              })}
            </svg>
          </div>
        </div>
      )}

      {subTab === 'graph' && graphTrace && curGraph && (
        <div className="space-y-4">
          <div className="rounded-xl border border-slate-200 bg-white p-4 shadow-xs flex flex-col items-center">
            <div className="w-full flex items-center justify-between mb-2 text-xs">
              <span className="font-semibold text-slate-700">
                {graphTrace.directed ? 'Directed' : 'Undirected'} Graph
              </span>
              <span className="font-mono text-emerald-700 font-medium">
                Visited: {curGraph.visitOrder.join(' → ') || '—'}
              </span>
            </div>

            <svg viewBox={`0 0 ${gSize} ${gSize}`} className="w-full max-w-[270px] h-auto rounded-lg bg-slate-50 border border-slate-200">
              <defs>
                <marker id="arrowhead" markerWidth="8" markerHeight="6" refX="22" refY="3" orient="auto">
                  <polygon points="0 0, 8 3, 0 6" fill="#64748b" />
                </marker>
              </defs>

              {graphTrace.adjMatrix.map((row, u) =>
                row.map((w, v) => {
                  if (w <= 0) return null;
                  if (!graphTrace.directed && v < u) return null;
                  const p1 = gCoords[u];
                  const p2 = gCoords[v];
                  if (!p1 || !p2) return null;
                  const isRelax =
                    curGraph.relaxEdge &&
                    ((curGraph.relaxEdge.u === u && curGraph.relaxEdge.v === v) ||
                      (!graphTrace.directed && curGraph.relaxEdge.u === v && curGraph.relaxEdge.v === u));
                  const mx = (p1.x + p2.x) / 2;
                  const my = (p1.y + p2.y) / 2;
                  return (
                    <g key={`e-${u}-${v}`}>
                      <line
                        x1={p1.x}
                        y1={p1.y}
                        x2={p2.x}
                        y2={p2.y}
                        stroke={isRelax ? (curGraph.relaxEdge?.relaxed ? '#10b981' : '#f59e0b') : '#cbd5e1'}
                        strokeWidth={isRelax ? 3 : 2}
                        markerEnd={graphTrace.directed ? 'url(#arrowhead)' : undefined}
                      />
                      <rect x={mx - 9} y={my - 8} width={18} height={15} rx={4} fill="#ffffff" stroke="#e2e8f0" />
                      <text x={mx} y={my + 3} textAnchor="middle" fill="#334155" className="font-mono text-[9.5px] font-semibold">
                        {w}
                      </text>
                    </g>
                  );
                })
              )}

              {gCoords.map((pos, idx) => {
                const isCur = curGraph.currentVertex === idx;
                const isVis = curGraph.visited[idx] === 1;
                const distVal = curGraph.distances[idx];
                return (
                  <g
                    key={`v-${idx}`}
                    onClick={() => {
                      if (!pb.predictPaused || !graphTrace) return;
                      const nextS = graphTrace.steps[pb.stepIdx + 1];
                      const targetV = nextS?.relaxEdge ? nextS.relaxEdge.v : nextS?.currentVertex;
                      const ok = targetV === idx;
                      pb.submitPrediction(
                        ok,
                        ok ? `Correct! V${idx} is updated next.` : `C operates on V${targetV} next.`
                      );
                    }}
                    className={pb.predictPaused ? 'cursor-pointer' : 'cursor-default'}
                  >
                    <circle
                      cx={pos.x}
                      cy={pos.y}
                      r={19}
                      fill={isCur ? '#2563eb' : isVis ? '#d1fae5' : '#ffffff'}
                      stroke={isCur ? '#1d4ed8' : isVis ? '#10b981' : '#64748b'}
                      strokeWidth={isCur ? 3 : 2}
                    />
                    <text
                      x={pos.x}
                      y={pos.y + 4}
                      textAnchor="middle"
                      fill={isCur ? '#ffffff' : '#0f172a'}
                      className="font-mono text-xs font-bold"
                    >
                      V{idx}
                    </text>
                    {curGraph.distances.length > 0 && (
                      <text x={pos.x} y={pos.y + 30} textAnchor="middle" fill="#1d4ed8" className="font-mono text-[9.5px] font-semibold">
                        d={distVal >= 0 ? distVal : '∞'}
                      </text>
                    )}
                  </g>
                );
              })}
            </svg>
          </div>

          <div className="grid grid-cols-1 md:grid-cols-2 gap-3">
            <div className="rounded-xl border border-slate-200 bg-white p-3.5 shadow-xs overflow-x-auto">
              <h4 className="text-[11px] font-semibold uppercase tracking-wider text-slate-500 mb-2">Adjacency Matrix</h4>
              <table className="font-mono text-[11px] border-collapse">
                <thead>
                  <tr>
                    <th className="p-1"></th>
                    {graphTrace.adjMatrix.map((_, j) => (
                      <th key={j} className="p-1 text-blue-700">V{j}</th>
                    ))}
                  </tr>
                </thead>
                <tbody>
                  {graphTrace.adjMatrix.map((row, i) => (
                    <tr key={i}>
                      <td className="p-1 font-semibold text-blue-700">V{i}</td>
                      {row.map((val, j) => (
                        <td
                          key={j}
                          className={`p-1 text-center border border-slate-200 min-w-[24px] ${
                            val > 0 ? 'bg-blue-50 text-blue-900 font-bold' : 'text-slate-400'
                          }`}
                        >
                          {val}
                        </td>
                      ))}
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>

            <div className="rounded-xl border border-slate-200 bg-white p-3.5 shadow-xs">
              <h4 className="text-[11px] font-semibold uppercase tracking-wider text-slate-500 mb-2">Adjacency List</h4>
              <div className="space-y-1 font-mono text-[11px] max-h-[190px] overflow-y-auto">
                {graphTrace.adjList.map((entry) => (
                  <div key={entry.vertex} className="flex flex-wrap items-center gap-1">
                    <span className="rounded bg-blue-100 px-1.5 py-0.5 text-blue-800 font-bold">V{entry.vertex}</span>
                    <span className="text-slate-400">→</span>
                    {entry.edges.length === 0 ? (
                      <span className="text-slate-400">NULL</span>
                    ) : (
                      entry.edges.map((e, idx) => (
                        <span key={idx} className="rounded border border-slate-200 bg-slate-50 px-1.5 py-0.5 text-slate-700">
                          V{e.to}({e.weight})
                        </span>
                      ))
                    )}
                  </div>
                ))}
              </div>
            </div>
          </div>
        </div>
      )}
    </div>
  );
};
