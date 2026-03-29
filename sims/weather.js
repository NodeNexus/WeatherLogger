// WeatherLogger.ino: a row a minute, 60 points of history, the clock comes from the browser.
import { approach } from '../kit.js';
const LOG_MS = 60000, HISTORY = 60, HEADER = 'time,uptime_s,temperature_c,humidity_pct,pressure_hpa\n';

export default {
  speed: 60,
  note: 'Time runs 60 times faster here, so a row is logged every second. The download is a real CSV file with the simulated readings.',
  controls: [
    { type: 'range', id: 'warmth', label: 'Temperature', min: -5, max: 45, step: 0.5, value: 27, unit: '°C' },
    { type: 'range', id: 'damp', label: 'Humidity', min: 10, max: 100, value: 58, unit: '%' },
    { type: 'range', id: 'air', label: 'Air pressure', min: 950, max: 1040, value: 978, unit: 'hPa' },
    { type: 'switch', id: 'sensor', label: 'Sensor connected', value: true },
  ],
  create(c) {
    const s = { t: c.warmth - 3, h: c.damp, p: c.air, on: true, offset: 0, rows: HEADER, history: [], nextLog: 0, now: 0 };
    for (let i = 0; i < 40; i++) log(s, c, i * LOG_MS); // the board has been running for a while already
    s.start = 40 * LOG_MS;
    s.nextLog = LOG_MS;
    return s;
  },
  step(s, c, dt, now) {
    s.now = now;
    s.t = approach(s.t, c.warmth + Math.sin(now / 400000) * 1.2, 1 / 600, dt);
    s.h = approach(s.h, c.damp, 1 / 600, dt);
    s.p = approach(s.p, c.air, 1 / 600, dt);
    if (now < s.nextLog) return;
    s.nextLog = now + LOG_MS;
    if (c.sensor) log(s, c, s.start + now);
  },
  get: {
    '/api/state': (s, c) => ({
      sensor: c.sensor, temperature: c.sensor ? s.t : NaN, humidity: c.sensor ? s.h : NaN, pressure: c.sensor ? s.p : NaN,
      logBytes: s.rows.length, history: s.history,
    }),
  },
  post: {
    '/api/clear': (s) => { s.rows = HEADER; s.history = []; return 'Log cleared.'; },
    '/api/clock': (s, c, { epoch }) => { s.offset = Number(epoch) - Math.floor((s.start + s.now) / 1000); return 'Clock set.'; },
  },
  download: { '/download': (s) => ['log.csv', s.rows] },
};

function log(s, c, uptimeMs) {
  const wobble = Math.sin(uptimeMs / 700000) * 0.7 + Math.sin(uptimeMs / 170000) * 0.2;
  const temperature = s.t + wobble, uptime = Math.floor(uptimeMs / 1000);
  const stamp = s.offset ? new Date((s.offset + uptime) * 1000).toISOString().slice(0, 19) : '';
  s.rows += `${stamp},${uptime},${temperature.toFixed(2)},${s.h.toFixed(1)},${s.p.toFixed(1)}\n`;
  s.history = [...s.history, Number(temperature.toFixed(1))].slice(-HISTORY);
  if (!s.start) s.t += 0.07; // warm up slowly during the part that ran before the page opened
}
