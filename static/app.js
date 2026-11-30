const $ = id => document.getElementById(id);
const format = (value, suffix = '') => value == null ? '—' : `${Math.round(value).toLocaleString()}${suffix}`;
let flights = [], selectedFlights = [], page = 0, busy = false, selectionVersion = 0;
const pageSize = 50;

async function getPage(path) {
  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), 40000);
  try {
    const response = await fetch(path, { signal: controller.signal });
    if (!response.headers.get('content-type')?.includes('application/json')) {
      throw new Error('The server returned a page instead of flight data. Start the app with docker compose up and open http://localhost:8080.');
    }
    const body = await response.json();
    if (!response.ok || body.status === 'error') throw new Error(body.message || 'Unable to load data. Please try again.');
    return body;
  } catch (error) {
    if (controller.signal.aborted) throw new Error('The flight-data request timed out. Please try Refresh data again.');
    throw error;
  } finally { clearTimeout(timer); }
}
async function get(path) {
  const result = await getPage(path);
  let next = result.meta?.next_offset;
  while (next != null) {
    const url = new URL(path, location.origin); url.searchParams.set('offset', next);
    const batch = await getPage(url.pathname + url.search);
    result.data.push(...batch.data); next = batch.meta.next_offset;
    if (batch.meta.stale) result.meta = { ...result.meta, stale: true, warning: batch.meta.warning };
  }
  // Different warm server instances can return slightly different live snapshots.
  if (Array.isArray(result.data) && result.data.every(item => typeof item.icao24 === 'string')) {
    result.data = [...new Map(result.data.map(f => [f.icao24, f])).values()];
  }
  return result;
}
function freshness(meta) {
  $('status').textContent = meta.stale ? 'Showing cached data' : 'Connected to OpenSky';
  const stamp = meta.source_time ? new Date(meta.source_time * 1000) : new Date(meta.fetched_at);
  $('updated').textContent = `Source: ${stamp.toLocaleString()} · Refreshes every 2 min`;
  $('notice').hidden = !meta.warning; $('notice').textContent = meta.warning || '';
}
function render() {
  const search = $('search').value.trim().toLowerCase(), country = $('country').value, minimum = $('min-altitude').value;
  const filtered = selectedFlights.filter(f => (!search || `${f.callsign} ${f.icao24} ${f.origin_country}`.toLowerCase().includes(search)) && (!country || f.origin_country === country) && (!minimum || (f.altitude_m !== null && f.altitude_m >= Number(minimum))));
  page = Math.min(page, Math.max(0, Math.ceil(filtered.length / pageSize) - 1));
  $('count').textContent = `${filtered.length.toLocaleString()} aircraft`;
  const fragment = document.createDocumentFragment();
  for (const flight of filtered.slice(page * pageSize, (page + 1) * pageSize)) {
    const row = document.createElement('tr'), identity = document.createElement('td');
    const title = document.createElement('strong'); title.textContent = flight.callsign || flight.icao24;
    const sub = document.createElement('small'); sub.textContent = flight.icao24;
    identity.append(title, sub); row.append(identity);
    for (const text of [flight.origin_country || '—', format(flight.altitude_m, ' m'), format(flight.velocity_kmh, ' km/h'), format(flight.heading, '°')]) {
      const td = document.createElement('td'); td.textContent = text; row.append(td);
    }
    const state = document.createElement('td'), pill = document.createElement('span');
    pill.className = `pill ${flight.on_ground === null ? 'unknown' : flight.on_ground ? 'ground' : ''}`;
    pill.textContent = flight.status; state.append(pill); row.append(state);
    const distance = document.createElement('td'); distance.textContent = format(flight.distance_km, ' km'); row.append(distance); fragment.append(row);
  }
  if (!filtered.length) {
    const row = document.createElement('tr'), td = document.createElement('td'); td.colSpan = 7; td.className = 'empty'; td.textContent = 'No aircraft match these filters. Try another region, airport or search.'; row.append(td); fragment.append(row);
  }
  $('rows').replaceChildren(fragment);
  $('page-info').textContent = filtered.length ? `${page * pageSize + 1}–${Math.min((page + 1) * pageSize, filtered.length)} of ${filtered.length.toLocaleString()}` : '0 results';
  $('previous').disabled = page === 0; $('next').disabled = (page + 1) * pageSize >= filtered.length;
}
async function selectView() {
  const version = ++selectionVersion, view = $('view').value;
  $('airport-controls').hidden = view !== 'nearby'; $('region-controls').hidden = view !== 'region';
  const descriptions = { all: 'Aircraft reported by the OpenSky receiver network.', airborne: 'Aircraft currently reported off the ground.', nearby: 'Airborne aircraft within the selected airport’s monitoring radius.', region: 'Aircraft whose positions fall inside the selected geographic bounds.' };
  $('view-description').textContent = descriptions[view]; page = 0;
  try {
    let result;
    if (view === 'nearby') result = await get(`/api/flights/nearby?airport=${encodeURIComponent($('airport').value)}`);
    if (view === 'region') {
      if (!$('region-controls').reportValidity()) return;
      result = await get(`/api/flights/region?${new URLSearchParams(new FormData($('region-controls')))}`);
    }
    if (version !== selectionVersion) return;
    selectedFlights = result ? result.data : view === 'airborne' ? flights.filter(f => f.on_ground === false) : flights;
    if (result) freshness(result.meta); render();
  } catch (error) { if (version !== selectionVersion) return; selectedFlights = []; render(); showError(error); }
}
function showError(error) {
  $('notice').hidden = false; $('notice').textContent = error.message;
  $('status').textContent = 'Data unavailable · retry using Refresh data';
}
async function refresh() {
  if (busy) return; busy = true; $('refresh').disabled = true; $('refresh').textContent = 'Refreshing…';
  $('status').textContent = 'Loading aircraft from OpenSky…';
  try {
    const result = await get('/api/flights'); flights = result.data;
    const airborne = flights.filter(f => f.on_ground === false);
    const average = key => { const values = airborne.map(f => f[key]).filter(v => v !== null); return values.length ? values.reduce((a, b) => a + b, 0) / values.length : null; };
    $('total').textContent = format(flights.length); $('airborne').textContent = format(airborne.length);
    $('altitude').textContent = format(average('altitude_m')); $('speed').textContent = format(average('velocity_kmh'));
    const previous = $('country').value; $('country').replaceChildren(new Option('All countries', ''));
    const countries = new Set(flights.map(f => f.origin_country).filter(Boolean)); if (previous) countries.add(previous);
    for (const country of [...countries].sort()) $('country').add(new Option(country, country)); $('country').value = previous;
    freshness(result.meta); await selectView();
  } catch (error) { showError(error); if (!flights.length) { selectedFlights = []; render(); } }
  finally { busy = false; $('refresh').disabled = false; $('refresh').textContent = 'Refresh data'; }
}
$('refresh').addEventListener('click', refresh);
$('view').addEventListener('change', selectView); $('airport').addEventListener('change', selectView);
$('region-controls').addEventListener('submit', event => { event.preventDefault(); selectView(); });
for (const id of ['search', 'country', 'min-altitude']) $(id).addEventListener('input', () => { page = 0; render(); });
$('previous').addEventListener('click', () => { page--; render(); }); $('next').addEventListener('click', () => { page++; render(); });
async function initialize() {
  if (location.protocol === 'file:') {
    showError(new Error('This page needs the API server. Run docker compose up, then open http://localhost:8080 instead of the HTML file.'));
    return;
  }
  // Airport availability must not block the global flight dashboard.
  const flightLoad = refresh();
  try { const result = await get('/api/airports'); for (const airport of result.data) $('airport').add(new Option(`${airport.code} · ${airport.name}`, airport.code)); }
  catch (error) { showError(error); }
  await flightLoad;
}
window.flightboardStarted = true;
initialize(); setInterval(() => { if (!document.hidden) refresh(); }, 120000);
