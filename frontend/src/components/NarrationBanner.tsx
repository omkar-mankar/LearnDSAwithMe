import React from 'react';
import { HelpCircle, Sparkles } from 'lucide-react';

interface NarrationBannerProps {
  stepNumber: number;
  totalSteps: number;
  operationTag?: string;
  explanation?: string;
  lineNumber?: number;
  predictPaused?: boolean;
  predictPrompt?: string;
  predictFeedback?: { correct: boolean; text: string } | null;
  onRevealNext?: () => void;
}

const TAG_STYLE: Record<string, string> = {
  COMPARE: 'bg-amber-100 text-amber-900 border-amber-300',
  SWAP: 'bg-rose-100 text-rose-900 border-rose-300',
  FREE: 'bg-rose-100 text-rose-900 border-rose-300',
  POP: 'bg-rose-100 text-rose-900 border-rose-300',
  DEQUEUE: 'bg-rose-100 text-rose-900 border-rose-300',
  OVERFLOW: 'bg-rose-100 text-rose-900 border-rose-300',
  UNDERFLOW: 'bg-rose-100 text-rose-900 border-rose-300',
  MALLOC: 'bg-blue-100 text-blue-900 border-blue-300',
  PUSH: 'bg-blue-100 text-blue-900 border-blue-300',
  ENQUEUE: 'bg-blue-100 text-blue-900 border-blue-300',
  POINTER_LINK: 'bg-blue-100 text-blue-900 border-blue-300',
  FOUND: 'bg-emerald-100 text-emerald-900 border-emerald-300',
  VISIT: 'bg-emerald-100 text-emerald-900 border-emerald-300',
  RELAX: 'bg-emerald-100 text-emerald-900 border-emerald-300',
  DONE: 'bg-emerald-100 text-emerald-900 border-emerald-300'
};

export const NarrationBanner: React.FC<NarrationBannerProps> = ({
  stepNumber,
  totalSteps,
  operationTag,
  explanation,
  lineNumber,
  predictPaused,
  predictPrompt,
  predictFeedback,
  onRevealNext
}) => {
  if (totalSteps === 0) return null;

  const tagCls =
    (operationTag && TAG_STYLE[operationTag]) ||
    'bg-slate-100 text-slate-800 border-slate-300';

  return (
    <div className="space-y-1.5">
      <div className="rounded-lg border border-slate-200 bg-white px-3 py-2 shadow-2xs">
        <div className="flex flex-wrap items-center justify-between gap-2 mb-1">
          <div className="flex items-center gap-1.5">
            <span className="rounded bg-slate-100 px-1.5 py-0.5 font-mono text-[11px] font-semibold text-slate-700">
              Step {stepNumber}/{totalSteps}
            </span>
            {operationTag && (
              <span className={`rounded border px-1.5 py-0.5 font-mono text-[11px] font-bold ${tagCls}`}>
                {operationTag}
              </span>
            )}
          </div>
          {lineNumber && (
            <span className="font-mono text-[11px] text-slate-500">
              C Line <strong className="text-amber-700">{lineNumber}</strong>
            </span>
          )}
        </div>
        <p className="text-xs sm:text-sm font-medium leading-snug text-slate-900">
          {explanation || 'Ready to execute.'}
        </p>
      </div>

      {predictPaused && (
        <div className="rounded-lg border-2 border-indigo-300 bg-indigo-50 px-3 py-2 flex flex-wrap items-center justify-between gap-2">
          <div className="flex items-start gap-2 flex-1 min-w-[180px]">
            <HelpCircle className="h-4 w-4 text-indigo-600 shrink-0 mt-0.5" />
            <div>
              <div className="text-[11px] font-bold uppercase tracking-wider text-indigo-800">
                Predict Next Step
              </div>
              <p className="text-xs text-indigo-900">
                {predictPrompt || 'Click what changes next, or reveal.'}
              </p>
              {predictFeedback && (
                <p className={`mt-1 text-xs font-semibold ${predictFeedback.correct ? 'text-emerald-700' : 'text-rose-700'}`}>
                  {predictFeedback.text}
                </p>
              )}
            </div>
          </div>
          {onRevealNext && (
            <button
              onClick={onRevealNext}
              className="flex items-center gap-1 rounded-md bg-indigo-600 px-2.5 py-1 text-xs font-semibold text-white hover:bg-indigo-700 transition"
            >
              <Sparkles className="h-3 w-3" />
              Reveal
            </button>
          )}
        </div>
      )}
    </div>
  );
};
