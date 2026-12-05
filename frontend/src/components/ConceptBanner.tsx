import React, { useState } from 'react';
import { BookOpen, ChevronDown, ChevronUp } from 'lucide-react';
import { CONCEPTS } from '../data/concepts';

interface ConceptBannerProps {
  conceptKey: string;
}

export const ConceptBanner: React.FC<ConceptBannerProps> = ({ conceptKey }) => {
  const [expanded, setExpanded] = useState(false);
  const guide = CONCEPTS[conceptKey];
  if (!guide) return null;

  return (
    <div className="rounded-lg border border-blue-200/80 bg-blue-50/70 px-3 py-1.5 text-slate-700">
      <div className="flex flex-wrap items-center justify-between gap-2">
        <div className="flex items-center gap-2 min-w-0">
          <BookOpen className="h-3.5 w-3.5 text-blue-700 shrink-0" />
          <span className="text-xs font-semibold text-slate-900 truncate">{guide.title}</span>
          <span className="hidden sm:inline-block rounded-full bg-white px-2 py-0.5 text-[10px] font-medium text-blue-700 border border-blue-200">
            {guide.complexity}
          </span>
        </div>

        <button
          type="button"
          onClick={() => setExpanded((e) => !e)}
          className="flex items-center gap-1 text-[11px] font-semibold text-blue-700 hover:text-blue-900 shrink-0"
        >
          {expanded ? 'Hide Guide' : 'How it works'}
          {expanded ? <ChevronUp className="h-3.5 w-3.5" /> : <ChevronDown className="h-3.5 w-3.5" />}
        </button>
      </div>

      {expanded && (
        <div className="mt-1.5 pt-1.5 border-t border-blue-200/60 space-y-1 text-xs text-slate-600">
          <p>
            <span className="font-semibold text-slate-800">Analogy: </span>
            {guide.analogy}
          </p>
          <p className="leading-relaxed">{guide.howItWorks}</p>
        </div>
      )}
    </div>
  );
};
