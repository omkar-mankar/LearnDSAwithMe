import React, { useCallback, useEffect, useState } from 'react';
import {
  BarChart3,
  BookOpenCheck,
  GitBranch,
  GraduationCap,
  Layers,
  Link2,
  LogOut,
  Moon,
  Sun,
  UserCheck,
  X
} from 'lucide-react';
import {
  fetchCurrentUser,
  fetchHealth,
  updateStudentProgress,
  type AuthUser
} from './api/client';
import type { HealthResponse, InspectorPayload, ModuleId } from './types/trace';
import { CodeMemoryInspector } from './components/CodeMemoryInspector';
import { QuizPanel } from './components/QuizPanel';
import { AuthPortal } from './components/AuthPortal';
import { ProfileModal } from './components/ProfileModal';
import { Module1StackQueue } from './components/modules/Module1StackQueue';
import { Module2LinkedList } from './components/modules/Module2LinkedList';
import { Module3TreeGraph } from './components/modules/Module3TreeGraph';
import { Module4SearchSort } from './components/modules/Module4SearchSort';

interface ModuleMeta {
  id: ModuleId;
  shortTitle: string;
  icon: React.ComponentType<{ className?: string }>;
}

const MODULES: ModuleMeta[] = [
  { id: 'co1_stack_queue', shortTitle: '1. Stacks & Queues', icon: Layers },
  { id: 'co2_linked_list', shortTitle: '2. Linked Lists', icon: Link2 },
  { id: 'co3_tree_graph', shortTitle: '3. Trees & Graphs', icon: GitBranch },
  { id: 'co4_search_sort', shortTitle: '4. Search & Sort', icon: BarChart3 }
];

export function App() {
  const [activeModule, setActiveModule] = useState<ModuleId>('co1_stack_queue');
  const [health, setHealth] = useState<HealthResponse | null>(null);
  const [healthError, setHealthError] = useState<string | null>(null);
  const [showQuizModal, setShowQuizModal] = useState(false);
  const [showProfileModal, setShowProfileModal] = useState(false);

  const [theme, setTheme] = useState<'light' | 'dark'>(() => {
    const saved = localStorage.getItem('dsa_theme');
    return saved === 'dark' ? 'dark' : 'light';
  });

  const [authToken, setAuthToken] = useState<string | null>(() =>
    localStorage.getItem('dsa_auth_token')
  );
  const [user, setUser] = useState<AuthUser | null>(null);
  const [authChecking, setAuthChecking] = useState<boolean>(() =>
    Boolean(localStorage.getItem('dsa_auth_token'))
  );

  const [telemetry, setTelemetry] = useState<InspectorPayload>({ variables: {} });

  useEffect(() => {
    const root = document.documentElement;
    if (theme === 'dark') {
      root.classList.add('dark');
    } else {
      root.classList.remove('dark');
    }
    localStorage.setItem('dsa_theme', theme);
  }, [theme]);

  useEffect(() => {
    fetchHealth()
      .then((h) => {
        setHealth(h);
        setHealthError(null);
      })
      .catch((err) => {
        setHealthError(err instanceof Error ? err.message : 'Backend server offline');
      });

    const token = localStorage.getItem('dsa_auth_token');
    if (token) {
      fetchCurrentUser(token)
        .then((u) => {
          setUser(u);
          setAuthToken(token);
        })
        .catch(() => {
          localStorage.removeItem('dsa_auth_token');
          setAuthToken(null);
          setUser(null);
        })
        .finally(() => setAuthChecking(false));
    } else {
      setAuthChecking(false);
    }
  }, []);

  // Track visited modules in student profile
  useEffect(() => {
    if (!authToken || !user) return;
    if (user.progress?.modulesVisited?.includes(activeModule)) return;
    updateStudentProgress(authToken, { moduleVisited: activeModule })
      .then((updated) => setUser(updated))
      .catch(() => {});
  }, [activeModule, authToken, user]);

  const handleLoginSuccess = (token: string, loggedInUser: AuthUser) => {
    localStorage.setItem('dsa_auth_token', token);
    setAuthToken(token);
    setUser(loggedInUser);
  };

  const handleLogout = () => {
    localStorage.removeItem('dsa_auth_token');
    setAuthToken(null);
    setUser(null);
    setShowProfileModal(false);
    setShowQuizModal(false);
  };

  const handleQuizAnswer = (isCorrect: boolean) => {
    if (!authToken) return;
    updateStudentProgress(authToken, {
      quizDeltaCorrect: isCorrect ? 1 : 0,
      quizDeltaTotal: 1
    })
      .then((updated) => setUser(updated))
      .catch(() => {});
  };

  const handleTelemetryUpdate = useCallback((payload: InspectorPayload) => {
    setTelemetry(payload);
  }, []);

  if (authChecking) {
    return (
      <div className="min-h-screen flex items-center justify-center bg-slate-100 dark:bg-slate-950 text-slate-600 dark:text-slate-300 text-sm">
        Loading your DSA Studio session...
      </div>
    );
  }

  // Show Registration -> Login Landing Website until authenticated
  if (!user) {
    return (
      <AuthPortal
        theme={theme}
        onToggleTheme={() => setTheme((t) => (t === 'light' ? 'dark' : 'light'))}
        engineOnline={Boolean(health?.ok)}
        onLoginSuccess={handleLoginSuccess}
      />
    );
  }

  return (
    <div className="flex flex-col min-h-screen md:h-screen md:overflow-hidden bg-slate-100/80 dark:bg-slate-950 text-slate-800 dark:text-slate-100 transition-colors">
      {/* Compact Single-Row Top Navigation Bar */}
      <header className="shrink-0 flex flex-wrap items-center justify-between gap-2 border-b border-slate-200 dark:border-slate-800 bg-white dark:bg-slate-900 px-4 py-2 shadow-2xs">
        <div className="flex items-center gap-3 flex-wrap">
          <div className="flex items-center gap-2 mr-1">
            <div className="flex h-7 w-7 items-center justify-center rounded-lg bg-blue-600 text-white">
              <BookOpenCheck className="h-4 w-4" />
            </div>
            <span className="text-sm font-bold text-slate-900 dark:text-white tracking-tight">
              LearnDSAwithME
            </span>
          </div>

          <nav className="flex flex-wrap items-center gap-1">
            {MODULES.map((mod) => {
              const Icon = mod.icon;
              const isActive = activeModule === mod.id;
              return (
                <button
                  key={mod.id}
                  onClick={() => setActiveModule(mod.id)}
                  className={`flex items-center gap-1.5 rounded-lg px-2.5 py-1.5 text-xs font-semibold transition ${
                    isActive
                      ? 'bg-blue-600 text-white shadow-2xs'
                      : 'text-slate-600 dark:text-slate-300 hover:bg-slate-100 dark:hover:bg-slate-800'
                  }`}
                >
                  <Icon className="h-3.5 w-3.5" />
                  <span>{mod.shortTitle}</span>
                </button>
              );
            })}
          </nav>
        </div>

        {/* Right Corner Controls: Quiz, Student Profile, Logout, C11 Status, Dark/Light Mode */}
        <div className="flex items-center gap-2">
          <button
            onClick={() => setShowQuizModal(true)}
            className="flex items-center gap-1.5 rounded-lg border border-indigo-200 bg-indigo-50 px-2.5 py-1.5 text-xs font-semibold text-indigo-700 hover:bg-indigo-100 transition"
          >
            <GraduationCap className="h-3.5 w-3.5" />
            <span className="hidden sm:inline">Practice Quiz</span>
          </button>

          <button
            onClick={() => setShowProfileModal(true)}
            title="View Student Profile & Progress"
            className="flex items-center gap-1.5 rounded-lg border border-slate-200 dark:border-slate-700 bg-slate-50 dark:bg-slate-800 px-2.5 py-1.5 text-xs font-semibold text-slate-800 dark:text-slate-100 hover:border-blue-400 transition"
          >
            <UserCheck className="h-3.5 w-3.5 text-emerald-600 dark:text-emerald-400" />
            <span className="max-w-[110px] truncate">{user.name}</span>
          </button>

          <button
            onClick={handleLogout}
            title="Logout"
            className="flex items-center gap-1 rounded-lg border border-slate-300 dark:border-slate-700 bg-white dark:bg-slate-800 px-2 py-1.5 text-xs font-medium text-slate-600 dark:text-slate-300 hover:text-rose-600 hover:bg-slate-50 dark:hover:bg-slate-700 transition"
          >
            <LogOut className="h-3.5 w-3.5" />
            <span className="hidden xl:inline">Logout</span>
          </button>

          {health?.ok ? (
            <span className="hidden lg:inline-flex items-center gap-1.5 rounded-full bg-emerald-50 px-2.5 py-1 text-[11px] font-semibold text-emerald-700 border border-emerald-200">
              <span className="h-1.5 w-1.5 rounded-full bg-emerald-500" />
              C11 Ready
            </span>
          ) : (
            <span
              title={healthError || 'Checking backend'}
              className="hidden lg:inline-flex rounded-full bg-rose-50 px-2.5 py-1 text-[11px] font-semibold text-rose-700 border border-rose-200"
            >
              C11 Offline
            </span>
          )}

          <button
            onClick={() => setTheme((t) => (t === 'light' ? 'dark' : 'light'))}
            title={theme === 'light' ? 'Switch to Dark Mode' : 'Switch to Light Mode'}
            aria-label="Toggle Dark and Light Mode"
            className="flex items-center justify-center rounded-lg border border-slate-300 dark:border-slate-700 bg-white dark:bg-slate-800 p-1.5 text-slate-700 dark:text-amber-300 hover:bg-slate-100 dark:hover:bg-slate-700 transition"
          >
            {theme === 'light' ? <Moon className="h-4 w-4" /> : <Sun className="h-4 w-4" />}
          </button>
        </div>
      </header>

      {/* One-Frame 50/50 Side-by-Side Split Studio */}
      <div className="flex-1 min-h-0 grid grid-cols-1 md:grid-cols-2 gap-3 p-3 md:overflow-hidden">
        <section className="flex flex-col min-h-0 md:overflow-y-auto space-y-2.5 pr-0.5">
          {activeModule === 'co1_stack_queue' && (
            <Module1StackQueue onTelemetryUpdate={handleTelemetryUpdate} />
          )}
          {activeModule === 'co2_linked_list' && (
            <Module2LinkedList onTelemetryUpdate={handleTelemetryUpdate} />
          )}
          {activeModule === 'co3_tree_graph' && (
            <Module3TreeGraph onTelemetryUpdate={handleTelemetryUpdate} />
          )}
          {activeModule === 'co4_search_sort' && (
            <Module4SearchSort onTelemetryUpdate={handleTelemetryUpdate} />
          )}
        </section>

        <section className="flex flex-col min-h-[480px] md:min-h-0 md:h-full overflow-hidden">
          <CodeMemoryInspector moduleId={activeModule} telemetry={telemetry} />
        </section>
      </div>

      {/* Practice Quiz Modal */}
      {showQuizModal && (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-slate-900/45 backdrop-blur-[1px] p-4">
          <div className="w-full max-w-xl rounded-2xl bg-white dark:bg-slate-900 shadow-xl border border-slate-200 dark:border-slate-700 overflow-hidden">
            <div className="flex items-center justify-between border-b border-slate-200 dark:border-slate-800 px-4 py-3 bg-slate-50 dark:bg-slate-800/70">
              <span className="text-sm font-bold text-slate-900 dark:text-white">
                C-Verified Practice Check
              </span>
              <button
                onClick={() => setShowQuizModal(false)}
                className="rounded-lg p-1 text-slate-500 hover:bg-slate-200 dark:hover:bg-slate-700"
              >
                <X className="h-4 w-4" />
              </button>
            </div>
            <div className="p-4">
              <QuizPanel moduleId={activeModule} onAnswerRecorded={handleQuizAnswer} />
            </div>
          </div>
        </div>
      )}

      {/* Student Profile & Progress Modal */}
      {showProfileModal && (
        <ProfileModal
          user={user}
          onClose={() => setShowProfileModal(false)}
          onLogout={handleLogout}
        />
      )}
    </div>
  );
}

export default App;
