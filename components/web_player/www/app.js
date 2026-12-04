/*
 * SD card browser and player. All state comes from GET /api/state; commands
 * only ask for a change and then render the next poll.
 */
'use strict';

const entriesBody = document.getElementById('entries');
const emptyLine = document.getElementById('empty');
const banner = document.getElementById('banner');
const pathLine = document.getElementById('path');
const upButton = document.getElementById('up');
const stateLabel = document.getElementById('state-label');
const nowFile = document.getElementById('now-file');
const elapsed = document.getElementById('elapsed');
const total = document.getElementById('total');
const bar = document.getElementById('bar');
const pauseButton = document.getElementById('pause');
const resumeButton = document.getElementById('resume');
const stopButton = document.getElementById('stop');
const volume = document.getElementById('volume');
const volumeValue = document.getElementById('volume-value');
const linkStatus = document.getElementById('link-status');

let currentPath = '/';
let lastState = null;
let draggingVolume = false;

function showError(message) {
  banner.textContent = message;
  banner.classList.remove('hidden');
}

function clearError() {
  banner.textContent = '';
  banner.classList.add('hidden');
}

function humanSize(bytes) {
  if (bytes < 1024) return bytes + ' B';
  const units = ['KB', 'MB', 'GB', 'TB'];
  let value = bytes / 1024;
  let unit = 0;
  while (value >= 1024 && unit < units.length - 1) {
    value /= 1024;
    unit++;
  }
  return (value >= 10 ? value.toFixed(0) : value.toFixed(1)) + ' ' + units[unit];
}

function formatTime(ms) {
  const seconds = Math.floor((ms || 0) / 1000);
  const minutes = Math.floor(seconds / 60);
  return minutes + ':' + String(seconds % 60).padStart(2, '0');
}

function parentPath(path) {
  if (path === '/') return '/';
  const index = path.lastIndexOf('/');
  return index <= 0 ? '/' : path.slice(0, index);
}

function navigate(path) {
  currentPath = path;
  if (location.hash.slice(1) !== path) {
    location.hash = path;
  }
  loadListing();
}

function renderBreadcrumb() {
  pathLine.textContent = '';
  const parts = currentPath.split('/').filter(Boolean);
  const root = document.createElement('a');
  root.href = '#/';
  root.textContent = '/';
  root.addEventListener('click', (event) => {
    event.preventDefault();
    navigate('/');
  });
  pathLine.appendChild(root);
  let prefix = '';
  for (const part of parts) {
    prefix += '/' + part;
    const separator = document.createElement('span');
    separator.textContent = ' / ';
    pathLine.appendChild(separator);
    const link = document.createElement('a');
    link.href = '#' + prefix;
    link.textContent = part;
    link.addEventListener('click', (event) => {
      event.preventDefault();
      navigate(prefix);
    });
    pathLine.appendChild(link);
  }
  upButton.hidden = currentPath === '/';
}

function renderListing(entries) {
  entriesBody.textContent = '';
  entries.sort((a, b) => {
    if (a.dir !== b.dir) return a.dir ? -1 : 1;
    return a.name.localeCompare(b.name, undefined, {sensitivity: 'base'});
  });

  for (const entry of entries) {
    const row = document.createElement('tr');

    const nameCell = document.createElement('td');
    const name = document.createElement('span');
    name.textContent = entry.dir ? '📁 ' + entry.name : '🎵 ' + entry.name;
    if (entry.dir) {
      name.className = 'folder';
      name.addEventListener('click', () => navigate((currentPath === '/' ? '' : currentPath) + '/' + entry.name));
    }
    nameCell.appendChild(name);
    row.appendChild(nameCell);

    const sizeCell = document.createElement('td');
    sizeCell.textContent = entry.dir ? '' : humanSize(entry.size || 0);
    row.appendChild(sizeCell);

    const actionCell = document.createElement('td');
    if (!entry.dir && entry.playable) {
      const play = document.createElement('button');
      play.type = 'button';
      play.textContent = 'Play';
      play.addEventListener('click', () => playFile((currentPath === '/' ? '' : currentPath) + '/' + entry.name));
      actionCell.appendChild(play);
    }
    row.appendChild(actionCell);
    entriesBody.appendChild(row);
  }
  emptyLine.classList.toggle('hidden', entries.length !== 0);
}

async function loadListing() {
  renderBreadcrumb();
  try {
    const response = await fetch('/api/list?path=' + encodeURIComponent(currentPath), {cache: 'no-store'});
    const payload = await response.json().catch(() => null);
    if (!response.ok) {
      const message = payload && payload.error ? payload.error.message : 'Listing failed';
      if (payload && payload.error && payload.error.code === 'sd_unavailable') {
        showError('SD card not available');
      } else {
        showError(message);
      }
      renderListing([]);
      return;
    }
    clearError();
    renderListing(payload.entries || []);
  } catch (error) {
    showError('Cannot reach the board');
    renderListing([]);
  }
}

async function command(path, body) {
  const response = await fetch(path, {
    method: 'POST',
    headers: {'X-Player': '1', 'Content-Type': 'text/plain'},
    body: body === undefined ? '' : body,
  });
  const payload = await response.json().catch(() => null);
  if (!response.ok) {
    const message = payload && payload.error ? payload.error.message : 'Command failed';
    showError(message);
    return false;
  }
  clearError();
  if (payload) applyState(payload);
  return true;
}

async function playFile(path) {
  await command('/api/play', path);
}

function applyState(state) {
  lastState = state;
  const names = {stopped: 'Stopped', playing: 'Playing', paused: 'Paused', error: 'Error'};
  stateLabel.textContent = state.selftest ? 'Self-test running' : (names[state.state] || state.state);
  nowFile.textContent = state.file ? ' ' + state.file : '';
  elapsed.textContent = formatTime(state.position_ms);
  total.textContent = formatTime(state.duration_ms);
  const percent = state.duration_ms > 0 ? Math.min(100, 100 * state.position_ms / state.duration_ms) : 0;
  bar.style.width = percent + '%';

  pauseButton.hidden = state.selftest || state.state !== 'playing';
  resumeButton.hidden = state.selftest || state.state !== 'paused';
  stopButton.disabled = state.selftest || (state.state !== 'playing' && state.state !== 'paused' && state.state !== 'error');

  if (!draggingVolume) {
    volume.value = state.volume;
    volumeValue.textContent = state.volume;
  }
  volume.disabled = false;

  if (state.state === 'error' && state.error) {
    showError(state.error.message || state.error.code);
  } else if (!state.selftest) {
    clearError();
  }
  if (state.selftest) {
    showError('Self-test running');
  }
}

async function pollState() {
  try {
    const response = await fetch('/api/state', {cache: 'no-store'});
    if (!response.ok) throw new Error('state');
    const state = await response.json();
    linkStatus.textContent = state.card ? 'SD card ready' : 'No SD card';
    applyState(state);
  } catch (error) {
    linkStatus.textContent = 'Disconnected';
  }
}

upButton.addEventListener('click', () => navigate(parentPath(currentPath)));
pauseButton.addEventListener('click', () => command('/api/pause'));
resumeButton.addEventListener('click', () => command('/api/resume'));
stopButton.addEventListener('click', () => command('/api/stop'));

volume.addEventListener('input', () => {
  draggingVolume = true;
  volumeValue.textContent = volume.value;
});
volume.addEventListener('change', async () => {
  const value = volume.value;
  await command('/api/volume', value);
  draggingVolume = false;
});

window.addEventListener('hashchange', () => {
  const hash = decodeURIComponent(location.hash.slice(1));
  if (hash && hash !== currentPath) {
    currentPath = hash;
    loadListing();
  }
});

function start() {
  const hash = decodeURIComponent(location.hash.slice(1));
  currentPath = hash && hash.startsWith('/') ? hash : '/';
  if (!location.hash) location.hash = '/';
  loadListing();
  pollState();
  setInterval(pollState, 1000);
}

start();
