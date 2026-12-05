import React, { useEffect, useMemo, useRef, useState } from 'react';
import {
  BookOpen,
  Check,
  Clock,
  Code2,
  Copy,
  FileCode2,
  HelpCircle,
  Table2,
  X
} from 'lucide-react';
import type { InspectorPayload, ModuleId, SourceResponse } from '../types/trace';
import { fetchLabSource, fetchModuleSource, type LabSourceResponse } from '../api/client';
import { findGlossesInLine, type CGloss } from '../data/cGlosses';
import { findLabActiveLine, resolveLabTopic } from '../data/labLineMatcher';

interface CodeMemoryInspectorProps {
  moduleId: ModuleId;
  telemetry: InspectorPayload;
}

const C_KEYWORDS = new Set([
  'if', 'else', 'for', 'while', 'do', 'switch', 'case', 'default', 'break',
  'continue', 'return', 'struct', 'typedef', 'sizeof', 'const', 'static',
  'int', 'char', 'double', 'float', 'long', 'void', 'size_t', 'NULL', 'true', 'false'
]);

function highlightCLine(line: string): React.ReactNode {
  const trimmed = line.trimStart();
  if (trimmed.startsWith('#')) {
    return <span className="text-purple-700 dark:text-purple-300">{line}</span>;
  }
  if (trimmed.startsWith('//') || trimmed.startsWith('/*') || trimmed.startsWith('*')) {
    return <span className="text-slate-400 dark:text-slate-500 italic">{line}</span>;
  }

  const tokens = line.split(/(\s+|[(){}[\];,.+-/*%=<>!&|]+|"[^"]*"|'[^']*')/g);
  return tokens.map((tok, i) => {
    if (!tok) return null;
    if (tok.startsWith('"') || tok.startsWith("'")) {
      return <span key={i} className="text-emerald-700 dark:text-emerald-300">{tok}</span>;
    }
    if (C_KEYWORDS.has(tok)) {
      return <span key={i} className="text-blue-700 dark:text-sky-400 font-semibold">{tok}</span>;
    }
    if (/^\d+(\.\d+)?$/.test(tok)) {
      return <span key={i} className="text-amber-700 dark:text-amber-300">{tok}</span>;
    }
    return <span key={i}>{tok}</span>;
  });
}

export const CodeMemoryInspector: React.FC<CodeMemoryInspectorProps> = ({
  moduleId,
  telemetry
}) => {
  const [labData, setLabData] = useState<LabSourceResponse | null>(null);
  const [engineData, setEngineData] = useState<SourceResponse | null>(null);
  const [codeMode, setCodeMode] = useState<'lab' | 'engine'>('lab');
  const [activeGloss, setActiveGloss] = useState<CGloss | null>(null);
  const [copied, setCopied] = useState(false);
  const [error, setError] = useState<string | null>(null);
  const activeLineRef = useRef<HTMLDivElement | null>(null);

  const labTopic = resolveLabTopic(moduleId, telemetry.activeOp);

  useEffect(() => {
    let cancelled = false;
    setError(null);
    setActiveGloss(null);
    fetchLabSource(labTopic)
      .then((res) => {
        if (!cancelled) setLabData(res);
      })
      .catch((err) => {
        if (!cancelled) setError(err.message);
      });
    return () => {
      cancelled = true;
    };
  }, [labTopic]);

  useEffect(() => {
    let cancelled = false;
    fetchModuleSource(moduleId)
      .then((res) => {
        if (!cancelled) setEngineData(res);
      })
      .catch(() => {});
    return () => {
      cancelled = true;
    };
  }, [moduleId]);

  const lines = useMemo(() => {
    const text = codeMode === 'lab' ? labData?.source || '' : engineData?.source || '';
    return text ? text.split(/\r?\n/) : [];
  }, [codeMode, labData, engineData]);

  const activeLine = useMemo(() => {
    if (codeMode === 'engine') return telemetry.lineNumber;
    return findLabActiveLine(lines, labTopic, telemetry);
  }, [codeMode, lines, labTopic, telemetry]);

  useEffect(() => {
    if (activeLineRef.current) {
      activeLineRef.current.scrollIntoView({
        behavior: 'smooth',
        block: 'center'
      });
    }
  }, [activeLine, codeMode, labTopic]);

  const handleCopy = () => {
    const text = codeMode === 'lab' ? labData?.source || '' : engineData?.source || '';
    if (!text) return;
    navigator.clipboard?.writeText(text);
    setCopied(true);
    setTimeout(() => setCopied(false), 1800);
  };

  const varEntries = Object.entries(telemetry.variables || {});
  const fileLabel = codeMode === 'lab' ? labData?.fileName || 'lab.c' : engineData?.cFile || 'engine.c';

  return (
    <aside className="flex h-full flex-col rounded-xl border border-slate-200 bg-white shadow-xs overflow-hidden">
      {/* Code Viewer Header & Mode Toggle */}
      <div className="flex flex-wrap items-center justify-between gap-2 border-b border-slate-200 bg-slate-50 px-3 py-2">
        <div className="flex items-center gap-2">
          <Code2 className="h-4 w-4 text-blue-600" />
          <span className="text-xs font-bold text-slate-800">{fileLabel}</span>
          {activeLine && (
            <span className="rounded bg-amber-100 px-1.5 py-0.5 font-mono text-[11px] font-bold text-amber-900 border border-amber-300">
              Line {activeLine}
            </span>
          )}
        </div>

        <div className="flex items-center gap-1.5">
          <div className="flex rounded-lg border border-slate-200 bg-white p-0.5 text-[11px]">
            <button
              onClick={() => setCodeMode('lab')}
              className={`flex items-center gap-1 rounded-md px-2 py-1 font-medium transition ${
                codeMode === 'lab'
                  ? 'bg-blue-600 text-white'
                  : 'text-slate-600 hover:text-slate-900'
              }`}
            >
              <BookOpen className="h-3 w-3" />
              Simple Lab Code
            </button>
            <button
              onClick={() => setCodeMode('engine')}
              className={`flex items-center gap-1 rounded-md px-2 py-1 font-medium transition ${
                codeMode === 'engine'
                  ? 'bg-blue-600 text-white'
                  : 'text-slate-600 hover:text-slate-900'
              }`}
            >
              <FileCode2 className="h-3 w-3" />
              Engine C
            </button>
          </div>

          <button
            onClick={handleCopy}
            title="Copy full C program to run in GCC"
            className="flex items-center gap-1 rounded-lg border border-slate-200 bg-white px-2 py-1 text-[11px] font-medium text-slate-600 hover:bg-slate-100"
          >
            {copied ? <Check className="h-3 w-3 text-emerald-600" /> : <Copy className="h-3 w-3" />}
            {copied ? 'Copied' : 'Copy'}
          </button>
        </div>
      </div>

      {/* Clickable C Concept Gloss Popover */}
      {activeGloss && (
        <div className="border-b border-blue-200 bg-blue-50 px-3 py-2 flex items-start justify-between gap-3">
          <div>
            <div className="text-xs font-bold text-blue-900">{activeGloss.title}</div>
            <p className="text-xs text-blue-800 mt-0.5 leading-snug">{activeGloss.explanation}</p>
          </div>
          <button
            onClick={() => setActiveGloss(null)}
            className="text-blue-600 hover:text-blue-900 p-0.5"
            aria-label="Close gloss"
          >
            <X className="h-4 w-4" />
          </button>
        </div>
      )}

      {/* Synchronized C Code Body */}
      <div className="flex-1 overflow-auto bg-slate-50/70 p-2 font-mono text-[12px] leading-5 min-h-[200px]">
        {error ? (
          <div className="p-3 text-rose-600">{error}</div>
        ) : (
          lines.map((lineText, idx) => {
            const lineNum = idx + 1;
            const isActive = activeLine === lineNum;
            const glosses = findGlossesInLine(lineText);

            return (
              <React.Fragment key={lineNum}>
                {isActive && telemetry.explanation && (
                  <div className="my-1 ml-10 rounded-md border border-amber-300 bg-amber-50 px-2.5 py-1 font-sans text-[11px] text-amber-900">
                    <span className="font-bold uppercase mr-1.5">
                      [{telemetry.operationTag || 'STEP'}]
                    </span>
                    {telemetry.explanation}
                  </div>
                )}
                <div
                  ref={isActive ? activeLineRef : undefined}
                  className={`flex items-center justify-between rounded px-2 py-0.5 transition-colors ${
                    isActive
                      ? 'bg-amber-100/95 border-l-4 border-amber-500 text-slate-900 font-medium'
                      : 'text-slate-700 hover:bg-slate-100'
                  }`}
                >
                  <div className="flex items-start min-w-0">
                    <span
                      className={`mr-3 w-7 shrink-0 select-none text-right ${
                        isActive ? 'text-amber-800 font-bold' : 'text-slate-400'
                      }`}
                    >
                      {lineNum}
                    </span>
                    <span className="whitespace-pre">{highlightCLine(lineText) || ' '}</span>
                  </div>
                  {glosses.length > 0 && (
                    <button
                      onClick={() => setActiveGloss(glosses[0])}
                      title={`Explain ${glosses[0].pattern}`}
                      className="ml-2 shrink-0 inline-flex items-center gap-1 rounded bg-blue-100/80 px-1.5 py-0.5 font-sans text-[10px] font-semibold text-blue-700 hover:bg-blue-200 transition"
                    >
                      <HelpCircle className="h-3 w-3" />
                      Explain
                    </button>
                  )}
                </div>
              </React.Fragment>
            );
          })
        )}
      </div>

      {/* Live C Variable & Memory Watch Table */}
      <div className="border-t border-slate-200 bg-white p-3">
        <div className="flex items-center justify-between mb-1.5">
          <div className="flex items-center gap-1.5">
            <Table2 className="h-3.5 w-3.5 text-blue-600" />
            <h3 className="text-[11px] font-bold uppercase tracking-wider text-slate-700">
              Live C Variable Watch
            </h3>
          </div>
          {typeof telemetry.timeUs === 'number' && (
            <div className="flex items-center gap-1 rounded-md bg-emerald-50 px-2 py-0.5 border border-emerald-200 text-[10.5px] font-medium text-emerald-700">
              <Clock className="h-3 w-3" />
              <span>{telemetry.timeUs.toFixed(1)} µs</span>
              {typeof telemetry.clockMs === 'number' && (
                <span className="text-emerald-600/80">
                  (clock: {telemetry.clockMs.toFixed(2)} ms)
                </span>
              )}
            </div>
          )}
        </div>

        <div className="max-h-[125px] overflow-y-auto rounded-lg border border-slate-200">
          <table className="w-full text-left text-xs">
            <thead className="bg-slate-50 border-b border-slate-200 text-[10.5px] text-slate-500">
              <tr>
                <th className="py-1 px-2.5 font-semibold">Variable</th>
                <th className="py-1 px-2.5 font-semibold">Value</th>
                <th className="py-1 px-2.5 font-semibold text-right">Status</th>
              </tr>
            </thead>
            <tbody className="divide-y divide-slate-100 font-mono text-[11px]">
              {varEntries.length === 0 ? (
                <tr>
                  <td colSpan={3} className="py-2 text-center font-sans text-slate-400">
                    Run any operation to inspect live C variables.
                  </td>
                </tr>
              ) : (
                varEntries.map(([key, val]) => {
                  const prevVal = telemetry.prevVariables?.[key];
                  const changed =
                    prevVal !== undefined && String(prevVal) !== String(val);
                  return (
                    <tr
                      key={key}
                      className={changed ? 'bg-blue-50/80 transition-colors' : 'bg-white'}
                    >
                      <td className="py-1 px-2.5 font-semibold text-slate-700">{key}</td>
                      <td className="py-1 px-2.5 text-slate-900">{String(val)}</td>
                      <td className="py-1 px-2.5 text-right font-sans">
                        {changed ? (
                          <span className="rounded bg-blue-100 px-1.5 py-0.5 text-[9.5px] font-bold text-blue-700">
                            UPDATED
                          </span>
                        ) : (
                          <span className="text-[10px] text-slate-400">active</span>
                        )}
                      </td>
                    </tr>
                  );
                })
              )}
            </tbody>
          </table>
        </div>
      </div>
    </aside>
  );
};
