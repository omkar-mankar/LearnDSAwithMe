import React from 'react';
import {
  Play,
  Pause,
  ChevronLeft,
  ChevronRight,
  RotateCcw,
  BrainCircuit
} from 'lucide-react';

interface PlaybackControlsProps {
  currentStep: number;
  totalSteps: number;
  isPlaying: boolean;
  speedMs: number;
  predictMode?: boolean;
  onTogglePredictMode?: () => void;
  onPlayPause: () => void;
  onPrev: () => void;
  onNext: () => void;
  onReset: () => void;
  onSeek: (step: number) => void;
  onSpeedChange: (ms: number) => void;
}

export const PlaybackControls: React.FC<PlaybackControlsProps> = ({
  currentStep,
  totalSteps,
  isPlaying,
  speedMs,
  predictMode = false,
  onTogglePredictMode,
  onPlayPause,
  onPrev,
  onNext,
  onReset,
  onSeek,
  onSpeedChange
}) => {
  const speedLabel =
    speedMs <= 280 ? 'Fast' : speedMs <= 750 ? 'Normal' : 'Slow';

  return (
    <div className="rounded-lg border border-slate-200 bg-white px-3 py-2 shadow-2xs space-y-1.5">
      <div className="flex flex-wrap items-center justify-between gap-2">
        <div className="flex items-center gap-1">
          <button
            onClick={onReset}
            disabled={totalSteps === 0 || currentStep === 0}
            title="Restart"
            className="flex items-center gap-1 rounded-md border border-slate-300 bg-white px-2 py-1 text-[11px] font-medium text-slate-700 hover:bg-slate-50 disabled:opacity-40"
          >
            <RotateCcw className="h-3 w-3" />
          </button>
          <button
            onClick={onPrev}
            disabled={totalSteps === 0 || currentStep <= 0}
            className="flex items-center gap-0.5 rounded-md border border-slate-300 bg-white px-2 py-1 text-[11px] font-medium text-slate-700 hover:bg-slate-50 disabled:opacity-40"
          >
            <ChevronLeft className="h-3.5 w-3.5" />
            Back
          </button>
          <button
            onClick={onPlayPause}
            disabled={totalSteps === 0}
            className="flex items-center gap-1 rounded-md bg-blue-600 px-3 py-1 text-[11px] font-semibold text-white hover:bg-blue-700 disabled:opacity-40"
          >
            {isPlaying ? <Pause className="h-3 w-3" /> : <Play className="h-3 w-3" />}
            {isPlaying ? 'Pause' : 'Play'}
          </button>
          <button
            onClick={onNext}
            disabled={totalSteps === 0 || currentStep >= totalSteps - 1}
            className="flex items-center gap-0.5 rounded-md border border-slate-300 bg-white px-2 py-1 text-[11px] font-medium text-slate-700 hover:bg-slate-50 disabled:opacity-40"
          >
            Next
            <ChevronRight className="h-3.5 w-3.5" />
          </button>
        </div>

        <div className="flex flex-1 items-center gap-2 min-w-[110px]">
          <input
            type="range"
            min={0}
            max={Math.max(0, totalSteps - 1)}
            value={Math.min(currentStep, Math.max(0, totalSteps - 1))}
            onChange={(e) => onSeek(Number(e.target.value))}
            disabled={totalSteps === 0}
            className="w-full accent-blue-600 cursor-pointer"
            aria-label="Timeline Scrubber"
          />
        </div>

        <div className="flex items-center gap-2">
          {onTogglePredictMode && (
            <button
              onClick={onTogglePredictMode}
              title="Pause before key steps so you can predict what happens next"
              className={`flex items-center gap-1 rounded-md border px-2 py-1 text-[11px] font-semibold transition ${
                predictMode
                  ? 'border-indigo-400 bg-indigo-50 text-indigo-800'
                  : 'border-slate-300 bg-white text-slate-600 hover:bg-slate-50'
              }`}
            >
              <BrainCircuit className="h-3 w-3" />
              Predict: {predictMode ? 'ON' : 'OFF'}
            </button>
          )}

          <div className="flex items-center gap-1 text-[11px] text-slate-600">
            <input
              type="range"
              min={150}
              max={1400}
              step={50}
              value={1550 - speedMs}
              onChange={(e) => onSpeedChange(1550 - Number(e.target.value))}
              className="w-16 accent-blue-600 cursor-pointer"
              title={`Speed: ${speedLabel}`}
            />
            <span className="w-10 font-medium text-slate-700">{speedLabel}</span>
          </div>
        </div>
      </div>
    </div>
  );
};
