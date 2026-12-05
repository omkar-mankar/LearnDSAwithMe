const crypto = require('crypto');
const fs = require('fs');
const path = require('path');

const DATA_DIR = path.join(__dirname, 'data');
const USERS_FILE = path.join(DATA_DIR, 'users.json');
const SECRET_FILE = path.join(DATA_DIR, '.auth_secret');

function ensureDataDir() {
  if (!fs.existsSync(DATA_DIR)) {
    fs.mkdirSync(DATA_DIR, { recursive: true });
  }
}

function getSecret() {
  if (process.env.AUTH_SECRET) return process.env.AUTH_SECRET;
  ensureDataDir();
  if (fs.existsSync(SECRET_FILE)) {
    return fs.readFileSync(SECRET_FILE, 'utf8').trim();
  }
  const secret = crypto.randomBytes(32).toString('hex');
  fs.writeFileSync(SECRET_FILE, secret, { mode: 0o600 });
  return secret;
}

const TOKEN_SECRET = getSecret();

function readUsers() {
  ensureDataDir();
  if (!fs.existsSync(USERS_FILE)) return [];
  try {
    const raw = fs.readFileSync(USERS_FILE, 'utf8');
    const parsed = JSON.parse(raw);
    return Array.isArray(parsed) ? parsed : [];
  } catch {
    return [];
  }
}

function writeUsers(users) {
  ensureDataDir();
  fs.writeFileSync(USERS_FILE, JSON.stringify(users, null, 2), 'utf8');
}

function hashPassword(password) {
  const salt = crypto.randomBytes(16).toString('hex');
  const hash = crypto.scryptSync(password, salt, 64).toString('hex');
  return `${salt}:${hash}`;
}

function verifyPassword(password, stored) {
  const [salt, keyHex] = String(stored || '').split(':');
  if (!salt || !keyHex) return false;
  const keyBuf = Buffer.from(keyHex, 'hex');
  const derivedBuf = crypto.scryptSync(password, salt, 64);
  if (keyBuf.length !== derivedBuf.length) return false;
  return crypto.timingSafeEqual(keyBuf, derivedBuf);
}

function signToken(payload) {
  const data = Buffer.from(JSON.stringify(payload)).toString('base64url');
  const sig = crypto.createHmac('sha256', TOKEN_SECRET).update(data).digest('base64url');
  return `${data}.${sig}`;
}

function verifyToken(token) {
  if (!token || typeof token !== 'string') return null;
  const parts = token.split('.');
  if (parts.length !== 2) return null;
  const [data, sig] = parts;
  const expected = crypto.createHmac('sha256', TOKEN_SECRET).update(data).digest('base64url');
  const a = Buffer.from(sig);
  const b = Buffer.from(expected);
  if (a.length !== b.length || !crypto.timingSafeEqual(a, b)) return null;
  try {
    const parsed = JSON.parse(Buffer.from(data, 'base64url').toString('utf8'));
    if (parsed.exp && Date.now() > parsed.exp) return null;
    return parsed;
  } catch {
    return null;
  }
}

function defaultProgress(p) {
  return {
    modulesVisited: Array.isArray(p?.modulesVisited) ? p.modulesVisited : [],
    quizCorrect: Number(p?.quizCorrect || 0),
    quizTotal: Number(p?.quizTotal || 0),
    totalRuns: Number(p?.totalRuns || 0)
  };
}

function sanitizeUser(u) {
  return {
    id: u.id,
    name: u.name,
    email: u.email,
    college: u.college || '',
    role: u.role || 'student',
    createdAt: u.createdAt,
    progress: defaultProgress(u.progress)
  };
}

function getAuthPayload(req) {
  const authHeader = req.headers.authorization || '';
  const token = authHeader.startsWith('Bearer ') ? authHeader.slice(7) : '';
  return verifyToken(token);
}

function registerAuthRoutes(app) {
  app.post('/api/auth/register', (req, res) => {
    const { name, email, password, college } = req.body || {};
    const cleanName = String(name || '').trim();
    const cleanEmail = String(email || '').trim().toLowerCase();
    const cleanCollege = String(college || '').trim();
    const passStr = String(password || '');

    if (cleanName.length < 2) {
      return res.status(400).json({ error: 'Name must be at least 2 characters.' });
    }
    if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(cleanEmail)) {
      return res.status(400).json({ error: 'Please enter a valid email address.' });
    }
    if (passStr.length < 6) {
      return res.status(400).json({ error: 'Password must be at least 6 characters.' });
    }

    const users = readUsers();
    if (users.some((u) => u.email === cleanEmail)) {
      return res.status(409).json({ error: 'An account with this email already exists. Please login.' });
    }

    const newUser = {
      id: crypto.randomUUID(),
      name: cleanName,
      email: cleanEmail,
      college: cleanCollege,
      role: 'student',
      passwordHash: hashPassword(passStr),
      createdAt: new Date().toISOString(),
      progress: defaultProgress(null)
    };

    users.push(newUser);
    writeUsers(users);

    const token = signToken({
      sub: newUser.id,
      email: newUser.email,
      exp: Date.now() + 7 * 24 * 60 * 60 * 1000
    });

    res.status(201).json({
      message: 'Registration successful! Please login with your credentials.',
      token,
      user: sanitizeUser(newUser)
    });
  });

  app.post('/api/auth/login', (req, res) => {
    const { email, password } = req.body || {};
    const cleanEmail = String(email || '').trim().toLowerCase();
    const passStr = String(password || '');

    if (!cleanEmail || !passStr) {
      return res.status(400).json({ error: 'Email and password are required.' });
    }

    const users = readUsers();
    const user = users.find((u) => u.email === cleanEmail);
    if (!user || !verifyPassword(passStr, user.passwordHash)) {
      return res.status(401).json({ error: 'Invalid email or password.' });
    }

    const token = signToken({
      sub: user.id,
      email: user.email,
      exp: Date.now() + 7 * 24 * 60 * 60 * 1000
    });

    res.json({ token, user: sanitizeUser(user) });
  });

  app.get('/api/auth/me', (req, res) => {
    const payload = getAuthPayload(req);
    if (!payload) {
      return res.status(401).json({ error: 'Not authenticated' });
    }

    const users = readUsers();
    const user = users.find((u) => u.id === payload.sub);
    if (!user) {
      return res.status(401).json({ error: 'User no longer exists' });
    }
    res.json({ user: sanitizeUser(user) });
  });

  app.post('/api/auth/progress', (req, res) => {
    const payload = getAuthPayload(req);
    if (!payload) {
      return res.status(401).json({ error: 'Not authenticated' });
    }

    const users = readUsers();
    const idx = users.findIndex((u) => u.id === payload.sub);
    if (idx === -1) {
      return res.status(401).json({ error: 'User no longer exists' });
    }

    const { moduleVisited, quizDeltaCorrect, quizDeltaTotal, runIncrement } = req.body || {};
    const prog = defaultProgress(users[idx].progress);

    if (moduleVisited && typeof moduleVisited === 'string' && !prog.modulesVisited.includes(moduleVisited)) {
      prog.modulesVisited.push(moduleVisited);
    }
    if (typeof quizDeltaCorrect === 'number' && quizDeltaCorrect > 0) {
      prog.quizCorrect += quizDeltaCorrect;
    }
    if (typeof quizDeltaTotal === 'number' && quizDeltaTotal > 0) {
      prog.quizTotal += quizDeltaTotal;
    }
    if (typeof runIncrement === 'number' && runIncrement > 0) {
      prog.totalRuns += runIncrement;
    }

    users[idx].progress = prog;
    writeUsers(users);
    res.json({ user: sanitizeUser(users[idx]) });
  });

  app.post('/api/auth/logout', (_req, res) => {
    res.json({ ok: true });
  });
}

module.exports = { registerAuthRoutes };
