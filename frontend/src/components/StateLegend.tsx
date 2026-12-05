import React from 'react';

export const StateLegend: React.FC = () => (
  <div className="flex flex-wrap items-center gap-x-3 gap-y-1 rounded-lg border border-slate-200 bg-white px-2.5 py-1 text-[10.5px] font-medium text-slate-600">
    <span className="flex items-center gap-1">
      <span className="h-2 w-2 rounded-xs bg-amber-400 border border-amber-500" />
      Comparing
    </span>
    <span className="flex items-center gap-1">
      <span className="h-2 w-2 rounded-xs bg-rose-500 border border-rose-600" />
      Swapping / Free
    </span>
    <span className="flex items-center gap-1">
      <span className="h-2 w-2 rounded-xs bg-emerald-500 border border-emerald-600" />
      Sorted / Found
    </span>
    <span className="flex items-center gap-1">
      <span className="h-2 w-2 rounded-xs bg-blue-500 border border-blue-600" />
      Active / Malloc
    </span>
  </div>
);
