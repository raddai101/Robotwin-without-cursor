// Serveur de test : sert la page GÉNÉRÉE (extraite de WebPage.h) + les assets, et relie le WebSocket (port 81) au simulateur C++.
import http from 'node:http'; import fs from 'node:fs'; import { spawn } from 'node:child_process';
import { createRequire } from 'node:module'; const require = createRequire('/home/claude/w/app/'); const { WebSocketServer } = require('ws');
const hdr = fs.readFileSync('/home/claude/w2/RoboTwin_ESP32/WebPage.h', 'utf8');
const page = [...hdr.matchAll(/R"RTWIN\(([\s\S]*?)\)RTWIN"/g)].map(m => m[1]).join('');
const APP = '/home/claude/w/app/node_modules/';
const files = { '/three.min.js': [APP + 'three/build/three.min.js', 'application/javascript'], '/f/geist.woff2': [APP + '@fontsource-variable/geist/files/geist-latin-wght-normal.woff2', 'font/woff2'], '/f/jetbrains-mono.woff2': [APP + '@fontsource-variable/jetbrains-mono/files/jetbrains-mono-latin-wght-normal.woff2', 'font/woff2'], '/f/space-grotesk.woff2': [APP + '@fontsource-variable/space-grotesk/files/space-grotesk-latin-wght-normal.woff2', 'font/woff2'] };
const sim = spawn('/tmp/sim_esp'); const clients = new Set(); const log = [];
let buf = ''; sim.stdout.on('data', d => { buf += d; let i; while ((i = buf.indexOf('\n')) >= 0) { const l = buf.slice(0, i); buf = buf.slice(i + 1); for (const c of clients) c.send(l); } });
const srv = http.createServer((q, r) => {
  if (q.url === '/') { r.writeHead(200, { 'content-type': 'text/html; charset=utf-8' }); return r.end(page); }
  if (q.url === '/__log') { r.writeHead(200, { 'content-type': 'application/json' }); return r.end(JSON.stringify(log)); }
  const f = files[q.url]; if (f) { r.writeHead(200, { 'content-type': f[1] }); return r.end(fs.readFileSync(f[0])); }
  r.writeHead(404); r.end();
}).listen(8099);
const wss = new WebSocketServer({ port: 81 });
wss.on('connection', ws => { clients.add(ws); sim.stdin.write('#HELLO\n'); ws.on('message', m => { const s = String(m); if (!s.startsWith('PING')) log.push(s); sim.stdin.write(s + '\n'); }); ws.on('close', () => { clients.delete(ws); if (!clients.size) sim.stdin.write('#BYE\n'); }); });
process.on('SIGTERM', () => { sim.kill(); process.exit(0); });
console.log('pret');
