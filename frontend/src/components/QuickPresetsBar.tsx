import React from 'react';
import { Sparkles } from 'lucide-react';

export interface StudentPreset {
  id: string;
  label: string;
  description?: string;
}

interface QuickPresetsBarProps {
  presets: StudentPreset[];
  activeId?: string;
  onSelect: (id: string) => void;
}

export const QuickPresetsBar: React.FC<QuickPresetsBarProps> = ({
  presets,
  activeId,
  onSelect
}) => {
  if (presets.length === 0) return null;

  return (
    <div className="rounded-lg border border-indigo-200/80 bg-indigo-50/50 px-2.5 py-1.5">
      <div className="flex flex-wrap items-center gap-1.5">
        <span className="flex items-center gap-1 text-[11px] font-bold text-indigo-800 mr-0.5">
          <Sparkles className="h-3 w-3 text-indigo-600" />
          Presets:
        </span>
        {presets.map((p) => {
          const isActive = activeId === p.id;
          return (
            <button
              key={p.id}
              type="button"
              title={p.description || p.label}
              onClick={() => onSelect(p.id)}
              className={`rounded-md border px-2 py-0.5 text-[11px] font-medium transition ${
                isActive
                  ? 'border-indigo-500 bg-indigo-600 text-white'
                  : 'border-indigo-200 bg-white text-indigo-800 hover:border-indigo-400 hover:bg-indigo-50'
              }`}
            >
              {p.label}
            </button>
          );
        })}
      </div>
    </div>
  );
};
