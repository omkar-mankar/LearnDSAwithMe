import React, { useState } from 'react';
import {
  BarChart3,
  BookOpenCheck,
  Building2,
  CheckCircle2,
  Code2,
  GitBranch,
  Layers,
  Link2,
  Lock,
  LogIn,
  Mail,
  Moon,
  Sun,
  User,
  UserPlus
} from 'lucide-react';
import { loginUser, registerUser, type AuthUser } from '../api/client';

interface AuthPortalProps {
  theme: 'light' | 'dark';
  onToggleTheme: () => void;
  engineOnline: boolean;
  onLoginSuccess: (token: string, user: AuthUser) => void;
}

export const AuthPortal: React.FC<AuthPortalProps> = ({
  theme,
  onToggleTheme,
  engineOnline,
  onLoginSuccess
}) => {
  const [tab, setTab] = useState<'register' | 'login'>('register');
  const [name, setName] = useState('');
  const [college, setCollege] = useState('');
  const [email, setEmail] = useState('');
  const [password, setPassword] = useState('');
  const [confirmPassword, setConfirmPassword] = useState('');

  const [loading, setLoading] = useState(false);
  const [error, setError] = useState<string | null>(null);
  const [successMsg, setSuccessMsg] = useState<string | null>(null);

  const handleRegister = async (e: React.FormEvent) => {
    e.preventDefault();
    setError(null);
    setSuccessMsg(null);

    if (password !== confirmPassword) {
      setError('Passwords do not match.');
      return;
    }

    setLoading(true);
    try {
      const res = await registerUser(name, email, password, college);
      setSuccessMsg(
        `Account created for ${res.user.name}! Now please login with your email and password.`
      );
      setPassword('');
      setConfirmPassword('');
      setTab('login');
    } catch (err) {
      setError(err instanceof Error ? err.message : 'Registration failed');
    } finally {
      setLoading(false);
    }
  };

  const handleLogin = async (e: React.FormEvent) => {
    e.preventDefault();
    setError(null);
    setLoading(true);
    try {
      const res = await loginUser(email, password);
      onLoginSuccess(res.token, res.user);
    } catch (err) {
      setError(err instanceof Error ? err.message : 'Login failed');
    } finally {
      setLoading(false);
    }
  };

  return (
    <div className="min-h-screen flex flex-col bg-slate-100/80 dark:bg-slate-950 text-slate-800 dark:text-slate-100 transition-colors">
      {/* Top Navbar */}
      <header className="flex items-center justify-between border-b border-slate-200 dark:border-slate-800 bg-white dark:bg-slate-900 px-6 py-3">
        <div className="flex items-center gap-2.5">
          <div className="flex h-8 w-8 items-center justify-center rounded-lg bg-blue-600 text-white">
            <BookOpenCheck className="h-4 w-4" />
          </div>
          <div>
            <span className="text-sm font-bold text-slate-900 dark:text-white">
              LearnDSAwithME
            </span>
            <p className="text-[11px] text-slate-500">Interactive C11 DSA Studio</p>
          </div>
        </div>

        <div className="flex items-center gap-2.5">
          <span
            className={`inline-flex items-center gap-1.5 rounded-full px-2.5 py-1 text-[11px] font-semibold border ${
              engineOnline
                ? 'bg-emerald-50 text-emerald-700 border-emerald-200'
                : 'bg-rose-50 text-rose-700 border-rose-200'
            }`}
          >
            <span
              className={`h-1.5 w-1.5 rounded-full ${
                engineOnline ? 'bg-emerald-500' : 'bg-rose-500'
              }`}
            />
            {engineOnline ? 'C11 Engine Ready' : 'C11 Offline'}
          </span>

          <button
            onClick={onToggleTheme}
            title={theme === 'light' ? 'Switch to Dark Mode' : 'Switch to Light Mode'}
            aria-label="Toggle Dark and Light Mode"
            className="flex items-center justify-center rounded-lg border border-slate-300 dark:border-slate-700 bg-white dark:bg-slate-800 p-2 text-slate-700 dark:text-amber-300 hover:bg-slate-100 dark:hover:bg-slate-700 transition"
          >
            {theme === 'light' ? <Moon className="h-4 w-4" /> : <Sun className="h-4 w-4" />}
          </button>
        </div>
      </header>

      {/* Main Hero + Auth Card */}
      <main className="flex-1 flex items-center justify-center p-5 lg:p-10">
        <div className="w-full max-w-5xl grid grid-cols-1 lg:grid-cols-12 gap-8 items-center">
          {/* Left: Platform Overview */}
          <div className="lg:col-span-6 space-y-5">
            <div className="inline-flex items-center gap-2 rounded-full border border-blue-200 bg-blue-50 px-3 py-1 text-xs font-semibold text-blue-700">
              <Code2 className="h-3.5 w-3.5" />
              100% Real C11 Backend Execution
            </div>

            <h1 className="text-2xl sm:text-3xl font-extrabold tracking-tight text-slate-900 dark:text-white leading-tight">
              Learn Data Structures &amp; Algorithms Visually — Side-by-Side with Simple C Code
            </h1>

            <p className="text-sm leading-relaxed text-slate-600 dark:text-slate-300">
              Register your student account and login to explore step-by-step animations, real pointer addresses, textbook C lab programs, and interactive quizzes.
            </p>

            <div className="grid grid-cols-1 sm:grid-cols-2 gap-3 pt-1">
              {[
                {
                  icon: Layers,
                  title: 'CO1: Stacks & Queues',
                  desc: 'CPU Scheduling, Circular Queue & Postfix Math'
                },
                {
                  icon: Link2,
                  title: 'CO2: Linked Lists',
                  desc: 'Dynamic malloc/free SLL & DLL Polynomials'
                },
                {
                  icon: GitBranch,
                  title: 'CO3: Trees & Graphs',
                  desc: 'BST Traversals, BFS, DFS & Dijkstra'
                },
                {
                  icon: BarChart3,
                  title: 'CO4: Search & Sort',
                  desc: 'Visual Traces & N=10,000 C Benchmarks'
                }
              ].map((item) => {
                const Icon = item.icon;
                return (
                  <div
                    key={item.title}
                    className="rounded-xl border border-slate-200 dark:border-slate-800 bg-white dark:bg-slate-900 p-3 shadow-2xs"
                  >
                    <div className="flex items-center gap-2 text-xs font-bold text-slate-900 dark:text-white">
                      <Icon className="h-4 w-4 text-blue-600 dark:text-blue-400" />
                      {item.title}
                    </div>
                    <p className="mt-1 text-[11px] text-slate-500">{item.desc}</p>
                  </div>
                );
              })}
            </div>
          </div>

          {/* Right: Register -> Login Card */}
          <div className="lg:col-span-6">
            <div className="rounded-2xl border border-slate-200 dark:border-slate-800 bg-white dark:bg-slate-900 shadow-lg overflow-hidden">
              {/* Step Indicator */}
              <div className="grid grid-cols-2 border-b border-slate-200 dark:border-slate-800 bg-slate-50 dark:bg-slate-800/60 p-2 gap-1.5">
                <button
                  type="button"
                  onClick={() => {
                    setTab('register');
                    setError(null);
                  }}
                  className={`flex items-center justify-center gap-1.5 rounded-xl py-2 text-xs font-bold transition ${
                    tab === 'register'
                      ? 'bg-blue-600 text-white shadow-xs'
                      : 'text-slate-600 dark:text-slate-300 hover:bg-slate-100 dark:hover:bg-slate-800'
                  }`}
                >
                  <UserPlus className="h-3.5 w-3.5" />
                  1. Register
                </button>
                <button
                  type="button"
                  onClick={() => {
                    setTab('login');
                    setError(null);
                  }}
                  className={`flex items-center justify-center gap-1.5 rounded-xl py-2 text-xs font-bold transition ${
                    tab === 'login'
                      ? 'bg-blue-600 text-white shadow-xs'
                      : 'text-slate-600 dark:text-slate-300 hover:bg-slate-100 dark:hover:bg-slate-800'
                  }`}
                >
                  <LogIn className="h-3.5 w-3.5" />
                  2. Login
                </button>
              </div>

              <div className="p-6">
                {successMsg && (
                  <div className="mb-4 flex items-start gap-2 rounded-xl border border-emerald-200 bg-emerald-50 px-3.5 py-2.5 text-xs text-emerald-800">
                    <CheckCircle2 className="h-4 w-4 shrink-0 mt-0.5 text-emerald-600" />
                    <span>{successMsg}</span>
                  </div>
                )}

                {error && (
                  <div className="mb-4 rounded-xl border border-rose-200 bg-rose-50 px-3.5 py-2.5 text-xs text-rose-700">
                    {error}
                  </div>
                )}

                {tab === 'register' ? (
                  <form onSubmit={handleRegister} className="space-y-3.5">
                    <div>
                      <h2 className="text-base font-bold text-slate-900 dark:text-white">
                        Create Your Student Account
                      </h2>
                      <p className="text-xs text-slate-500 mt-0.5">
                        Step 1: Register below, then login to start learning.
                      </p>
                    </div>

                    <div className="grid grid-cols-1 sm:grid-cols-2 gap-3">
                      <div>
                        <label className="block text-xs font-medium text-slate-700 dark:text-slate-300 mb-1">
                          Full Name *
                        </label>
                        <div className="relative">
                          <User className="h-4 w-4 text-slate-400 absolute left-3 top-2.5" />
                          <input
                            type="text"
                            required
                            minLength={2}
                            value={name}
                            onChange={(e) => setName(e.target.value)}
                            placeholder="Aarav Patel"
                            className="w-full rounded-lg border border-slate-300 pl-9 pr-3 py-2 text-xs"
                          />
                        </div>
                      </div>

                      <div>
                        <label className="block text-xs font-medium text-slate-700 dark:text-slate-300 mb-1">
                          College / Batch
                        </label>
                        <div className="relative">
                          <Building2 className="h-4 w-4 text-slate-400 absolute left-3 top-2.5" />
                          <input
                            type="text"
                            value={college}
                            onChange={(e) => setCollege(e.target.value)}
                            placeholder="MCA / B.Sc CS"
                            className="w-full rounded-lg border border-slate-300 pl-9 pr-3 py-2 text-xs"
                          />
                        </div>
                      </div>
                    </div>

                    <div>
                      <label className="block text-xs font-medium text-slate-700 dark:text-slate-300 mb-1">
                        Email Address *
                      </label>
                      <div className="relative">
                        <Mail className="h-4 w-4 text-slate-400 absolute left-3 top-2.5" />
                        <input
                          type="email"
                          required
                          value={email}
                          onChange={(e) => setEmail(e.target.value)}
                          placeholder="student@college.edu"
                          className="w-full rounded-lg border border-slate-300 pl-9 pr-3 py-2 text-xs"
                        />
                      </div>
                    </div>

                    <div className="grid grid-cols-1 sm:grid-cols-2 gap-3">
                      <div>
                        <label className="block text-xs font-medium text-slate-700 dark:text-slate-300 mb-1">
                          Password *
                        </label>
                        <div className="relative">
                          <Lock className="h-4 w-4 text-slate-400 absolute left-3 top-2.5" />
                          <input
                            type="password"
                            required
                            minLength={6}
                            value={password}
                            onChange={(e) => setPassword(e.target.value)}
                            placeholder="Min 6 chars"
                            className="w-full rounded-lg border border-slate-300 pl-9 pr-3 py-2 text-xs"
                          />
                        </div>
                      </div>

                      <div>
                        <label className="block text-xs font-medium text-slate-700 dark:text-slate-300 mb-1">
                          Confirm Password *
                        </label>
                        <div className="relative">
                          <Lock className="h-4 w-4 text-slate-400 absolute left-3 top-2.5" />
                          <input
                            type="password"
                            required
                            minLength={6}
                            value={confirmPassword}
                            onChange={(e) => setConfirmPassword(e.target.value)}
                            placeholder="Repeat password"
                            className="w-full rounded-lg border border-slate-300 pl-9 pr-3 py-2 text-xs"
                          />
                        </div>
                      </div>
                    </div>

                    <button
                      type="submit"
                      disabled={loading}
                      className="w-full rounded-xl bg-blue-600 py-2.5 text-xs font-bold text-white hover:bg-blue-700 disabled:opacity-50 transition shadow-xs"
                    >
                      {loading ? 'Creating Account...' : 'Register & Continue to Login →'}
                    </button>

                    <p className="text-center text-xs text-slate-500">
                      Already have an account?{' '}
                      <button
                        type="button"
                        onClick={() => {
                          setTab('login');
                          setError(null);
                        }}
                        className="font-semibold text-blue-600 dark:text-blue-400 hover:underline"
                      >
                        Login here
                      </button>
                    </p>
                  </form>
                ) : (
                  <form onSubmit={handleLogin} className="space-y-4">
                    <div>
                      <h2 className="text-base font-bold text-slate-900 dark:text-white">
                        Welcome Back! Student Login
                      </h2>
                      <p className="text-xs text-slate-500 mt-0.5">
                        Step 2: Enter your registered email and password to open the studio.
                      </p>
                    </div>

                    <div>
                      <label className="block text-xs font-medium text-slate-700 dark:text-slate-300 mb-1">
                        Email Address
                      </label>
                      <div className="relative">
                        <Mail className="h-4 w-4 text-slate-400 absolute left-3 top-2.5" />
                        <input
                          type="email"
                          required
                          value={email}
                          onChange={(e) => setEmail(e.target.value)}
                          placeholder="student@college.edu"
                          className="w-full rounded-lg border border-slate-300 pl-9 pr-3 py-2 text-xs"
                        />
                      </div>
                    </div>

                    <div>
                      <label className="block text-xs font-medium text-slate-700 dark:text-slate-300 mb-1">
                        Password
                      </label>
                      <div className="relative">
                        <Lock className="h-4 w-4 text-slate-400 absolute left-3 top-2.5" />
                        <input
                          type="password"
                          required
                          value={password}
                          onChange={(e) => setPassword(e.target.value)}
                          placeholder="Enter your password"
                          className="w-full rounded-lg border border-slate-300 pl-9 pr-3 py-2 text-xs"
                        />
                      </div>
                    </div>

                    <button
                      type="submit"
                      disabled={loading}
                      className="w-full rounded-xl bg-blue-600 py-2.5 text-xs font-bold text-white hover:bg-blue-700 disabled:opacity-50 transition shadow-xs"
                    >
                      {loading ? 'Signing In...' : 'Login to DSA Studio →'}
                    </button>

                    <p className="text-center text-xs text-slate-500">
                      Don’t have an account yet?{' '}
                      <button
                        type="button"
                        onClick={() => {
                          setTab('register');
                          setError(null);
                          setSuccessMsg(null);
                        }}
                        className="font-semibold text-blue-600 dark:text-blue-400 hover:underline"
                      >
                        Register first
                      </button>
                    </p>
                  </form>
                )}
              </div>
            </div>
          </div>
        </div>
      </main>
    </div>
  );
};
