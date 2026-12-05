import { useCallback, useEffect, useState } from 'react';

const KEY_DECISION_TAGS = new Set([
  'SWAP',
  'COMPARE',
  'MALLOC',
  'FREE',
  'POINTER_LINK',
  'PUSH',
  'POP',
  'ENQUEUE',
  'DEQUEUE',
  'VISIT',
  'RELAX',
  'FOUND',
  'INSERT_FRONT',
  'INSERT_REAR',
  'DELETE_FRONT',
  'DELETE_REAR'
]);

export function usePredictPlayback(
  totalSteps: number,
  getStepTag: (idx: number) => string | undefined
) {
  const [stepIdx, setStepIdx] = useState(0);
  const [isPlaying, setIsPlaying] = useState(false);
  const [speedMs, setSpeedMs] = useState(650);
  const [predictMode, setPredictMode] = useState(false);
  const [predictPaused, setPredictPaused] = useState(false);
  const [predictFeedback, setPredictFeedback] = useState<{
    correct: boolean;
    text: string;
  } | null>(null);

  const clearPredictState = useCallback(() => {
    setPredictPaused(false);
    setPredictFeedback(null);
  }, []);

  const tryAdvance = useCallback(() => {
    if (stepIdx >= totalSteps - 1) {
      setIsPlaying(false);
      return;
    }
    const nextIdx = stepIdx + 1;
    const nextTag = getStepTag(nextIdx);
    if (predictMode && !predictPaused && nextTag && KEY_DECISION_TAGS.has(nextTag)) {
      setIsPlaying(false);
      setPredictPaused(true);
      setPredictFeedback(null);
      return;
    }
    clearPredictState();
    setStepIdx(nextIdx);
  }, [stepIdx, totalSteps, predictMode, predictPaused, getStepTag, clearPredictState]);

  useEffect(() => {
    if (!isPlaying || totalSteps === 0) return;
    if (stepIdx >= totalSteps - 1) {
      setIsPlaying(false);
      return;
    }
    const timer = setTimeout(tryAdvance, speedMs);
    return () => clearTimeout(timer);
  }, [isPlaying, stepIdx, totalSteps, speedMs, tryAdvance]);

  const revealNext = useCallback(() => {
    if (stepIdx < totalSteps - 1) {
      setStepIdx((s) => Math.min(totalSteps - 1, s + 1));
    }
    clearPredictState();
  }, [stepIdx, totalSteps, clearPredictState]);

  const submitPrediction = useCallback(
    (isCorrect: boolean, message: string) => {
      if (!predictPaused) return;
      setPredictFeedback({ correct: isCorrect, text: message });
      setTimeout(() => {
        setStepIdx((s) => Math.min(totalSteps - 1, s + 1));
        setPredictPaused(false);
      }, 850);
    },
    [predictPaused, totalSteps]
  );

  const seek = useCallback(
    (idx: number) => {
      setIsPlaying(false);
      clearPredictState();
      setStepIdx(Math.max(0, Math.min(totalSteps - 1, idx)));
    },
    [totalSteps, clearPredictState]
  );

  const prev = useCallback(() => {
    setIsPlaying(false);
    clearPredictState();
    setStepIdx((s) => Math.max(0, s - 1));
  }, [clearPredictState]);

  const reset = useCallback(() => {
    setIsPlaying(false);
    clearPredictState();
    setStepIdx(0);
  }, [clearPredictState]);

  const togglePlay = useCallback(() => {
    if (predictPaused) {
      revealNext();
      return;
    }
    setIsPlaying((p) => !p);
  }, [predictPaused, revealNext]);

  const togglePredictMode = useCallback(() => {
    setPredictMode((m) => !m);
    clearPredictState();
  }, [clearPredictState]);

  return {
    stepIdx,
    setStepIdx,
    isPlaying,
    setIsPlaying,
    speedMs,
    setSpeedMs,
    predictMode,
    togglePredictMode,
    predictPaused,
    predictFeedback,
    revealNext,
    submitPrediction,
    seek,
    prev,
    next: tryAdvance,
    reset,
    togglePlay
  };
}
