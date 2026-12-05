import React from 'react';
import { Award, CheckCircle2, LogOut, Mail, User, X } from 'lucide-react';
import type { AuthUser } from '../api/client';

interface ProfileModalProps {
  user: AuthUser;
  onClose: () => void;
  onLogout: () => void;
}

const MODULE_LABELS: Record<string, string> = {
  co1_stack_queue: '1. Stacks & Queues',
  co2_linked_list: '2. Linked Lists & Polynomials',
  co3_tree_graph: '3. Trees & Graphs',
  co4_search_sort: '4. Search, Sort & Benchmark'
};

export const ProfileModal: React.FC<ProfileModalProps> = ({
  user,
  onClose,
  onLogout
}) => {
  const visited = user.progress?.modulesVisited || [];
  const quizCorrect = user.progress?.quizCorrect || 0;
  const quizTotal = user.progress?.quizTotal || 0;

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center bg-slate-950/50 backdrop-blur-[2px] p-4">
      <div className="w-full max-w-md rounded-2xl border border-slate-200 dark:border-slate-700 bg-white dark:bg-slate-900 shadow-2xl overflow-hidden">
        <div className="flex items-center justify-between border-b border-slate-200 dark:border-slate-800 px-5 py-3.5 bg-slate-50 dark:bg-slate-800/70">
          <div className="flex items-center gap-2">
            <User className="h-4 w-4 text-blue-600 dark:text-blue-400" />
            <h2 className="text-sm font-bold text-slate-900 dark:text-white">
              Student Profile &amp; Progress
            </h2>
          </div>
          <button
            onClick={onClose}
            className="rounded-lg p-1 text-slate-500 hover:bg-slate-200 dark:hover:bg-slate-700"
          >
            <X className="h-4 w-4" />
          </button>
        </div>

        <div className="p-5 space-y-4">
          <div className="flex items-center gap-3 rounded-xl border border-slate-200 dark:border-slate-800 bg-slate-50 dark:bg-slate-800/50 p-3.5">
            <div className="flex h-11 w-11 items-center justify-center rounded-full bg-blue-600 text-white font-bold text-base">
              {user.name.charAt(0).toUpperCase()}
            </div>
            <div className="min-w-0">
              <div className="text-sm font-bold text-slate-900 dark:text-white truncate">
                {user.name}
              </div>
              <div className="flex items-center gap-1 text-xs text-slate-500 truncate">
                <Mail className="h-3 w-3" />
                {user.email}
              </div>
              {user.college && (
                <div className="text-[11px] text-blue-700 dark:text-blue-300 font-medium mt-0.5">
                  {user.college}
                </div>
              )}
            </div>
          </div>

          <div className="grid grid-cols-2 gap-3">
            <div className="rounded-xl border border-slate-200 dark:border-slate-800 p-3 text-center">
              <div className="text-[11px] text-slate-500">Modules Explored</div>
              <div className="mt-0.5 text-lg font-bold text-blue-700 dark:text-blue-400">
                {visited.length} / 4
              </div>
            </div>
            <div className="rounded-xl border border-slate-200 dark:border-slate-800 p-3 text-center">
              <div className="text-[11px] text-slate-500 flex items-center justify-center gap-1">
                <Award className="h-3 w-3 text-amber-500" />
                Saved Quiz Score
              </div>
              <div className="mt-0.5 text-lg font-bold text-emerald-700 dark:text-emerald-400">
                {quizCorrect} / {quizTotal}
              </div>
            </div>
          </div>

          <div className="space-y-1.5">
            <div className="text-xs font-semibold text-slate-700 dark:text-slate-300">
              Syllabus Checklist
            </div>
            {Object.entries(MODULE_LABELS).map(([id, label]) => {
              const done = visited.includes(id);
              return (
                <div
                  key={id}
                  className={`flex items-center justify-between rounded-lg border px-3 py-2 text-xs ${
                    done
                      ? 'border-emerald-200 bg-emerald-50 text-emerald-900'
                      : 'border-slate-200 bg-slate-50 text-slate-500'
                  }`}
                >
                  <span>{label}</span>
                  {done ? (
                    <CheckCircle2 className="h-4 w-4 text-emerald-600" />
                  ) : (
                    <span className="text-[10px]">Not visited</span>
                  )}
                </div>
              );
            })}
          </div>

          <button
            onClick={onLogout}
            className="w-full flex items-center justify-center gap-1.5 rounded-xl border border-rose-200 bg-rose-50 py-2 text-xs font-semibold text-rose-700 hover:bg-rose-100 transition"
          >
            <LogOut className="h-3.5 w-3.5" />
            Logout
          </button>
        </div>
      </div>
    </div>
  );
};
