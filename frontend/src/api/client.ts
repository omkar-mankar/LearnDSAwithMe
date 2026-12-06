import type { HealthResponse, ModuleId, SourceResponse } from '../types/trace';

const API_BASE = '/api';

async function readJsonSafe(res: Response): Promise<Record<string, unknown>> {
  const text = await res.text();
  if (!text) return {};
  try {
    return JSON.parse(text) as Record<string, unknown>;
  } catch {
    return { error: text.slice(0, 200) };
  }
}

export interface StudentProgress {
  modulesVisited: string[];
  quizCorrect: number;
  quizTotal: number;
  totalRuns: number;
}

export interface AuthUser {
  id: string;
  name: string;
  email: string;
  college?: string;
  role: string;
  createdAt: string;
  progress: StudentProgress;
}

export interface AuthResponse {
  message?: string;
  token: string;
  user: AuthUser;
}

export async function registerUser(
  name: string,
  email: string,
  password: string,
  college = ''
): Promise<AuthResponse> {
  const res = await fetch(`${API_BASE}/auth/register`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ name, email, password, college })
  });
  const data = await readJsonSafe(res);
  if (!res.ok) {
    throw new Error(
      String(data.error || '') ||
        (res.status >= 500
          ? 'Backend API server (port 3001) is not running. Start it with: npm --prefix server start'
          : 'Registration failed')
    );
  }
  return data as unknown as AuthResponse;
}

export async function loginUser(email: string, password: string): Promise<AuthResponse> {
  const res = await fetch(`${API_BASE}/auth/login`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ email, password })
  });
  const data = await readJsonSafe(res);
  if (!res.ok) {
    throw new Error(
      String(data.error || '') ||
        (res.status >= 500
          ? 'Backend API server (port 3001) is not running. Start it with: npm --prefix server start'
          : 'Login failed')
    );
  }
  return data as unknown as AuthResponse;
}

export async function fetchCurrentUser(token: string): Promise<AuthUser> {
  const res = await fetch(`${API_BASE}/auth/me`, {
    headers: { Authorization: `Bearer ${token}` }
  });
  const data = await readJsonSafe(res);
  if (!res.ok) throw new Error(String(data.error || 'Session expired'));
  return data.user as AuthUser;
}

export async function updateStudentProgress(
  token: string,
  update: {
    moduleVisited?: string;
    quizDeltaCorrect?: number;
    quizDeltaTotal?: number;
    runIncrement?: number;
  }
): Promise<AuthUser> {
  const res = await fetch(`${API_BASE}/auth/progress`, {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json',
      Authorization: `Bearer ${token}`
    },
    body: JSON.stringify(update)
  });
  const data = await readJsonSafe(res);
  if (!res.ok) throw new Error(String(data.error || 'Failed to update progress'));
  return data.user as AuthUser;
}

export async function fetchHealth(): Promise<HealthResponse> {
  const res = await fetch(`${API_BASE}/health`);
  const data = await readJsonSafe(res);
  if (!res.ok) {
    throw new Error(String(data.error || `Backend server offline (${res.status})`));
  }
  return data as unknown as HealthResponse;
}

export interface LabSourceResponse {
  topic: string;
  fileName: string;
  source: string;
  lineCount: number;
}

export async function fetchModuleSource(module: ModuleId): Promise<SourceResponse> {
  const res = await fetch(`${API_BASE}/source/${module}`);
  if (!res.ok) throw new Error(`Failed to fetch C source for ${module}`);
  return res.json();
}

export async function fetchLabSource(topic: string): Promise<LabSourceResponse> {
  const res = await fetch(`${API_BASE}/lab-source/${topic}`);
  if (!res.ok) throw new Error(`Failed to fetch lab C source for ${topic}`);
  return res.json();
}

export async function runCModule<T>(
  module: ModuleId,
  op: string,
  params: Record<string, string | number | boolean>
): Promise<T> {
  const res = await fetch(`${API_BASE}/run/${module}`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ op, params })
  });
  const data = await readJsonSafe(res);
  if (!res.ok) {
    throw new Error(String(data.error || `C engine error (${res.status})`));
  }
  return data as T;
}
