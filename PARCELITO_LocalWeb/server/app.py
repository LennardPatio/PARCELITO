"""PARCELITO local Flask/SQLite prototype integrated into user's 2026 HTML site."""
import json, os, secrets, sqlite3
from functools import wraps
from pathlib import Path
from datetime import datetime, timezone
from flask import Flask, jsonify, request, session, redirect, send_from_directory, abort
from werkzeug.security import generate_password_hash, check_password_hash

ROOT=Path(__file__).resolve().parent
WEB=ROOT.parent/'web'
DB=Path(os.getenv('PARCELITO_DB',str(ROOT/'parcelito.sqlite3')))
DEVICE_KEY=os.getenv('PARCELITO_DEVICE_KEY','')
app=Flask(__name__, static_folder=str(WEB), static_url_path='')
app.secret_key=os.getenv('PARCELITO_SESSION_SECRET') or secrets.token_hex(32)
app.config.update(SESSION_COOKIE_HTTPONLY=True,SESSION_COOKIE_SAMESITE='Lax',SESSION_COOKIE_SECURE=os.getenv('PARCELITO_HTTPS')=='1')

def now():return datetime.now(timezone.utc).isoformat(timespec='seconds')
def conn():
 c=sqlite3.connect(DB,timeout=10);c.row_factory=sqlite3.Row;return c

def init_db():
 DB.parent.mkdir(parents=True,exist_ok=True)
 with conn() as c:
  c.executescript("""CREATE TABLE IF NOT EXISTS users(id INTEGER PRIMARY KEY,username TEXT UNIQUE NOT NULL,password_hash TEXT NOT NULL,created_at TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS status(id INTEGER PRIMARY KEY CHECK(id=1),payload TEXT NOT NULL,updated_at TEXT);
CREATE TABLE IF NOT EXISTS reports(id TEXT PRIMARY KEY,received_at TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS events(id INTEGER PRIMARY KEY,event_id TEXT UNIQUE,kind TEXT,detail TEXT,happened_at TEXT);
CREATE TABLE IF NOT EXISTS logs(id INTEGER PRIMARY KEY,log_id TEXT UNIQUE,payload TEXT,happened_at TEXT);
CREATE TABLE IF NOT EXISTS commands(id INTEGER PRIMARY KEY,action TEXT,issued_at TEXT,delivered_at TEXT);
CREATE TABLE IF NOT EXISTS sleep_logs(id INTEGER PRIMARY KEY,started_at TEXT,ended_at TEXT,seconds INTEGER);
""")
  c.execute("INSERT OR IGNORE INTO status(id,payload,updated_at) VALUES (1,'{}',NULL)")
init_db()

# Accept the event names emitted by the currently tested Nano firmware.
SLEEP_START_EVENTS = {'SLEEP_STARTED', 'SLEEP_BEGIN'}
SLEEP_END_EVENTS = {'WAKE_COMPLETE', 'SLEEP_END'}


def record_sleep_event(c, kind, happened_at):
    """Update sleep history using server receipt timestamps, in one transaction."""
    if kind in SLEEP_START_EVENTS:
        # Duplicate starts should not create overlapping sleep periods.
        open_sleep = c.execute(
            'SELECT id FROM sleep_logs WHERE ended_at IS NULL ORDER BY id DESC LIMIT 1'
        ).fetchone()
        if not open_sleep:
            c.execute('INSERT INTO sleep_logs(started_at) VALUES (?)', (happened_at,))
    elif kind in SLEEP_END_EVENTS:
        open_sleep = c.execute(
            'SELECT id, started_at FROM sleep_logs WHERE ended_at IS NULL ORDER BY id DESC LIMIT 1'
        ).fetchone()
        if open_sleep:
            start = datetime.fromisoformat(open_sleep['started_at'])
            end = datetime.fromisoformat(happened_at)
            seconds = int((end - start).total_seconds())
            if seconds >= 0:
                c.execute(
                    'UPDATE sleep_logs SET ended_at=?,seconds=? WHERE id=?',
                    (happened_at, seconds, open_sleep['id'])
                )


def backfill_existing_sleep_events():
    """Reconstruct real recorded cycles on first upgraded run, never synthesize events."""
    with conn() as c:
        if c.execute('SELECT 1 FROM sleep_logs LIMIT 1').fetchone():
            return
        rows = c.execute(
            """SELECT kind, happened_at FROM events
               WHERE kind IN ('SLEEP_STARTED','SLEEP_BEGIN','WAKE_COMPLETE','SLEEP_END')
               ORDER BY id ASC"""
        ).fetchall()
        for row in rows:
            record_sleep_event(c, row['kind'], row['happened_at'])


backfill_existing_sleep_events()

def logged(fn):
 @wraps(fn)
 def f(*a,**k):
  if not session.get('uid'):return jsonify(error='Sign in required'),401
  return fn(*a,**k)
 return f

def device():
 key=request.headers.get('X-Device-Key','')
 if not DEVICE_KEY or not secrets.compare_digest(DEVICE_KEY,key):abort(401)

def csrf():
 if not secrets.compare_digest(str(session.get('csrf','')),str(request.headers.get('X-CSRF-Token','!'))):abort(403)

@app.get('/')
def index():return redirect('/dashboard.html' if session.get('uid') else '/login.html')
@app.get('/dashboard.html')
def dashboard():
 if not session.get('uid'):return redirect('/login.html')
 return send_from_directory(WEB,'dashboard.html')
@app.get('/logout')
def logout():session.clear();return redirect('/login.html')
@app.post('/api/auth/signup')
def signup():
 d=request.get_json(silent=True) or {};u=str(d.get('username','')).strip();p=str(d.get('password',''))
 if not 3<=len(u)<=40 or not 10<=len(p)<=128:return jsonify(error='Username 3-40 chars; password at least 10 chars'),400
 try:
  with conn() as c:cur=c.execute('INSERT INTO users(username,password_hash,created_at) VALUES(?,?,?)',(u,generate_password_hash(p),now()));uid=cur.lastrowid
 except sqlite3.IntegrityError:return jsonify(error='Username already exists'),409
 session.clear();session['uid']=uid;session['csrf']=secrets.token_urlsafe(30);return jsonify(ok=True),201
@app.post('/api/auth/login')
def login():
 d=request.get_json(silent=True) or {};u=str(d.get('username',''));p=str(d.get('password',''))
 with conn() as c:r=c.execute('SELECT * FROM users WHERE username=?',(u,)).fetchone()
 if not r or not check_password_hash(r['password_hash'],p):return jsonify(error='Incorrect username or password'),401
 session.clear();session['uid']=r['id'];session['csrf']=secrets.token_urlsafe(30);return jsonify(ok=True)
@app.get('/api/me')
@logged
def me():return jsonify(csrf=session['csrf'])
@app.get('/api/status')
@logged
def status():
 with conn() as c:r=c.execute('SELECT * FROM status WHERE id=1').fetchone()
 return jsonify(status=json.loads(r['payload']),updated_at=r['updated_at'])
@app.get('/api/history')
@logged
def history():
 with conn() as c:
  events=[dict(x) for x in c.execute('SELECT * FROM events ORDER BY id DESC LIMIT 50')]
  logs=[dict(x) for x in c.execute('SELECT * FROM logs ORDER BY id DESC LIMIT 50')]
  sleeps=[dict(x) for x in c.execute('SELECT * FROM sleep_logs ORDER BY id DESC LIMIT 50')]
 return jsonify(events=events,logs=logs,sleeps=sleeps)
@app.post('/api/device/report')
def report():
 device();d=request.get_json(silent=True)
 if not isinstance(d,dict) or d.get('type') not in ('status','log','event'):return jsonify(error='Invalid report'),400
 eid=str(d.get('id',''))[:120]
 if not eid:return jsonify(error='Missing ID'),400
 typ=d['type'];time=now()
 with conn() as c:
  if c.execute('SELECT 1 FROM reports WHERE id=?',(eid,)).fetchone():return jsonify(ok=True,duplicate=True)
  c.execute('INSERT INTO reports(id,received_at) VALUES (?,?)',(eid,time))
  if typ=='status':
   payload=d.get('data',{})
   if not isinstance(payload,dict):abort(400)
   c.execute('UPDATE status SET payload=?,updated_at=? WHERE id=1',(json.dumps(payload),time))
  elif typ=='log':c.execute('INSERT INTO logs(log_id,payload,happened_at) VALUES (?,?,?)',(eid,json.dumps(d.get('data',{})),time))
  else:
   kind=str(d.get('kind',''))[:100];detail=str(d.get('detail',''))[:500]
   c.execute('INSERT INTO events(event_id,kind,detail,happened_at) VALUES (?,?,?,?)',(eid,kind,detail,time))
   record_sleep_event(c, kind, time)
 return jsonify(ok=True)
@app.get('/api/device/next-command')
def next_command():
 device()
 with conn() as c:
  r=c.execute('SELECT id,action FROM commands WHERE delivered_at IS NULL ORDER BY id LIMIT 1').fetchone()
  if not r:return jsonify(command=None)
  c.execute('UPDATE commands SET delivered_at=? WHERE id=?',(now(),r['id']))
 return jsonify(command=dict(r))
ALLOWED={'AUTO','MAINTENANCE','SLEEP','WAKE','CHECK','TEST_LED_GREEN','TEST_LED_RED','TEST_BUZZER'}
@app.post('/api/command')
@logged
def command():
 csrf();d=request.get_json(silent=True) or {};action=str(d.get('action','')).upper()
 if action not in ALLOWED:return jsonify(error='Unsupported command'),400
 with conn() as c:c.execute('INSERT INTO commands(action,issued_at) VALUES(?,?)',(action,now()))
 return jsonify(queued=action),202

if __name__=='__main__':
 if not DEVICE_KEY:raise SystemExit('Set PARCELITO_DEVICE_KEY first')
 app.run(host=os.getenv('PARCELITO_BIND','0.0.0.0'),port=int(os.getenv('PORT','8080')),debug=False)
