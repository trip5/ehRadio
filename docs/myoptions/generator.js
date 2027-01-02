// @ts-nocheck
/*  ehRadio myoptions Generator - generator.js
 *  Copyright (C) 2027 Trip5. Licensed from 2026-12-20 and later versions under LICENSE.txt.
 *  Not covered by the repository's GPLv3 LICENSE.
 *  Reads JSON config files and builds a dynamic hardware configuration page.
 *  State is serialized into the URL hash for shareable links.
 *
 * Sorry if it looks vibe-coded... it pretty much is.
 * 
 * The .json architecture is more important than how well-coded this javascript / html is
 * - Trip5
 */

'use strict';

// ============================================================
// State encoding helpers
// Legacy: base64 of UTF-8 JSON, URI-encoded. New: '~' + deflate-raw as base64url.
// ============================================================
var STATE_COMPRESSED_PREFIX = '~';

function legacyCompress(str) {
  try {
    return btoa(unescape(encodeURIComponent(str)));
  } catch(e) {
    return btoa(str);
  }
}

function legacyDecompress(b64) {
  try {
    return decodeURIComponent(escape(atob(b64)));
  } catch(e) {
    return atob(b64);
  }
}

function bytesToBase64Url(bytes) {
  var binary = '';
  for (var i = 0; i < bytes.length; i++) binary += String.fromCharCode(bytes[i]);
  return btoa(binary).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
}

function base64UrlToBytes(b64) {
  var s = b64.replace(/-/g, '+').replace(/_/g, '/');
  while (s.length % 4) s += '=';
  var binary = atob(s);
  var bytes = new Uint8Array(binary.length);
  for (var i = 0; i < binary.length; i++) bytes[i] = binary.charCodeAt(i);
  return bytes;
}

function encodeStateFragment(json) {
  var legacy = encodeURIComponent(legacyCompress(json));
  if (typeof CompressionStream === 'undefined') return Promise.resolve(legacy);
  try {
    var stream = new Blob([json]).stream().pipeThrough(new CompressionStream('deflate-raw'));
    return new Response(stream).arrayBuffer().then(function(buffer) {
      return STATE_COMPRESSED_PREFIX + bytesToBase64Url(new Uint8Array(buffer));
    }, function() {
      return legacy;
    });
  } catch (e) {
    return Promise.resolve(legacy);
  }
}

function decodeStateFragment(raw) {
  try {
    if (raw.charAt(0) === STATE_COMPRESSED_PREFIX) {
      if (typeof DecompressionStream === 'undefined') throw new Error('no DecompressionStream');
      var bytes = base64UrlToBytes(raw.substring(1));
      var stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('deflate-raw'));
      return new Response(stream).text().then(function(text) { return JSON.parse(text); });
    }
    return Promise.resolve(JSON.parse(legacyDecompress(decodeURIComponent(raw))));
  } catch (e) {
    return Promise.reject(e);
  }
}

// ============================================================
// Global state
// ============================================================
var gData = {
  boards: [],
  boardData: null,       // loaded board .json
  spi: [],
  display: [],
  audio: [],
  input: [],
  peripherals: [],
  locale: [],
  timezones: {},
  defaults: []
};

var gPioIni = '';  // platformio.ini template text
var gVersion = '2027.3';    // bump with any behaviour change; generator.html carries it as ?v=
var gCompact = false;       // the cloud-build request drops comments and the pin diagram
var gPinErrors = 0;         // pins that would fail to build; gates the cloud build
var gNameError = false;     // FIRMWARE_NAME under 7 chars; gates the cloud build
var CANONICAL_URL = 'https://trip5.github.io/ehRadio/myoptions/generator.html';
var FIRMWARE_NAME_DEFAULT = 'my firmware';   // placeholder and the value used when blank

// ============================================================
// Extended Firmware File block: builder name + release metadata
// ============================================================
var _urlStarred = false;       // the link asked for it with a leading * in the fragment
var _urlAmp = false;           // the link asked for multi mode with a leading &
var _multiMode = false;        // effective: & requested it, or the payload has more than one env
var _payloadBuilder = '';      // builder named by the link (legacy links may use v.BUILDER_NAME)
var _payloadUpdater = false;   // the link turned Enable Updater on

// ============================================================
// Environment columns: every DOM lookup goes through genEl/genOne/genAll
// so the same section code can be built once per environment.
// ============================================================
var gCols = [];           // column contexts, in order
var gActiveCol = null;    // the column scoped helpers resolve against
var gColCount = 0;        // id source for column roots

function withCol(col, fn) {
  var prev = gActiveCol;
  gActiveCol = col;
  try { return fn(); } finally { gActiveCol = prev; }
}

function genEl(id) {
  if (gActiveCol) {
    var el = gActiveCol.root.querySelector('#' + id);
    if (el) return el;
  }
  return document.getElementById(id);
}

function genOne(sel) {
  if (gActiveCol) {
    var el = gActiveCol.root.querySelector(sel);
    if (el) return el;
  }
  return document.querySelector(sel);
}

function genAll(sel) {
  if (gActiveCol) {
    var list = gActiveCol.root.querySelectorAll(sel);
    if (list.length) return list;
  }
  return document.querySelectorAll(sel);
}

function curCol() { return gActiveCol || gCols[0] || null; }
function curBoard() { var c = curCol(); return c ? c.boardData : null; }
function colRoot() { var c = curCol(); return c ? c.root : document; }
function eachCol(fn) { gCols.slice().forEach(function(col) { withCol(col, function() { fn(col); }); }); }

// Capture-phase listeners give element handlers the right column scope for the event.
function bindColEvents(col) {
  ['input', 'change', 'click'].forEach(function(type) {
    col.root.addEventListener(type, function() {
      var prev = gActiveCol;
      gActiveCol = col;
      setTimeout(function() { if (gActiveCol === col) gActiveCol = prev; }, 0);
    }, true);
  });
}

// platformio mcu -> the chipFamily spelling the flasher manifests need
var CHIP_FAMILIES = {
  esp32: 'ESP32', esp32s2: 'ESP32-S2', esp32s3: 'ESP32-S3',
  esp32c2: 'ESP32-C2', esp32c3: 'ESP32-C3', esp32c5: 'ESP32-C5',
  esp32c6: 'ESP32-C6', esp32h2: 'ESP32-H2', esp32p4: 'ESP32-P4'
};

function mcuKey(value) {
  return String(value || '').toLowerCase().replace(/[-_]/g, '');
}

function chipFamilyFromMcu(mcu) {
  var key = mcuKey(mcu);
  if (CHIP_FAMILIES[key]) return CHIP_FAMILIES[key];
  var m = key.match(/^esp32([a-z])(\d+)$/);
  return m ? 'ESP32-' + m[1].toUpperCase() + m[2] : '';
}

function boardMcu(bd) {
  return (bd && bd['board_build.mcu']) ? String(bd['board_build.mcu']) : '';
}

// ============================================================
// Bootstrap: fetch all JSON files in sequence
// ============================================================
function fetchJSON(url) {
  return fetch(url).then(function(r) {
    if (!r.ok) throw new Error('Failed to load: ' + url);
    return r.json();
  });
}

function fetchText(url) {
  return fetch(url).then(function(r) {
    if (!r.ok) throw new Error('Failed to load: ' + url);
    return r.text();
  });
}

// Public hosting is forbidden by LICENSE.txt; only the official page and local use run.
function hostAllowed() {
  var proto = location.protocol;
  if (proto === 'file:') return true;
  var host = location.hostname.toLowerCase().replace(/^\[|\]$/g, '');
  if (host === 'trip5.github.io') {
    return proto === 'https:' && location.pathname === '/ehRadio/myoptions/generator.html';
  }
  if (host === 'localhost' || host === '0.0.0.0' || host === '::1') return true;
  if (/^127\./.test(host)) return true;
  if (/^10\./.test(host)) return true;
  if (/^192\.168\./.test(host)) return true;
  if (/^172\.(1[6-9]|2\d|3[01])\./.test(host)) return true;
  if (/^169\.254\./.test(host)) return true;
  if (/^f[cd][0-9a-f]{2}:/.test(host) || /^fe80:/.test(host)) return true;
  return false;
}

function blockHostedCopy() {
  genEl('content').innerHTML =
    '<h1>ehRadio - myoptions Generator</h1>' +
    '<div id="topinfo">This copy of the generator may only run locally or at ' +
    '<a href="' + CANONICAL_URL + '">the official page</a>.</div>' +
    '<div class="gen-section"><div class="gen-section-title"><span>Not permitted here</span></div>' +
    '<p style="text-align:center">Hosting this page publicly is not permitted by ' +
    '<a href="LICENSE.txt">LICENSE.txt</a>. Use the official generator at ' +
    '<a href="' + CANONICAL_URL + '">' + CANONICAL_URL + '</a>.</p></div>';
}

if (!hostAllowed()) {
  blockHostedCopy();
} else {
  Promise.all([
    fetchJSON('boards.json'),
    fetchJSON('spi.json'),
    fetchJSON('display.json'),
    fetchJSON('audio.json'),
    fetchJSON('input.json'),
    fetchJSON('peripherals.json'),
    fetchJSON('locale.json'),
    fetchJSON('timezones.json'),
    fetchJSON('defaults.json'),
    fetchText('platformio.ini')
  ]).then(function(results) {
    gData.boards     = results[0];
    gData.spi        = results[1];
    gData.display    = results[2];
    gData.audio      = results[3];
    gData.input      = results[4];
    gData.peripherals= results[5];
    gData.locale     = results[6];
    var tzRaw        = results[7];
    gData.defaults   = results[8];
    gPioIni          = results[9];

    // timezones.json: ["Time Zone", {"Africa/Abidjan":"GMT0"}, {"Africa/Accra":"GMT0"}, ...]
    // Each timezone is its own object in the array. Merge them all.
    gData.timezones = {};
    if (Array.isArray(tzRaw)) {
      for (var ti = 1; ti < tzRaw.length; ti++) {
        if (tzRaw[ti] && typeof tzRaw[ti] === 'object') {
          Object.assign(gData.timezones, tzRaw[ti]);
        }
      }
    } else if (typeof tzRaw === 'object') {
      gData.timezones = tzRaw;
    }

    loadStateFromHash();
    // A fragment-only navigation does not reload the page, so a shared link would
    // otherwise need an F5. Re-run the loader whenever the hash changes.
    window.addEventListener('hashchange', loadStateFromHash);
  }).catch(function(err) {
    genEl('gen-root').innerHTML =
      '<div style="color:#C80C02;padding:20px;text-align:center;">Error loading configuration files: ' +
      err.message + '<br>Please serve this page via a local HTTP server.</div>';
  });
}

// ============================================================
// Unique ID counter for inputs
// ============================================================
var _idCounter = 0;
function uid(prefix) { return (prefix || 'f') + (++_idCounter); }

// ============================================================
// Pad/format helpers
// ============================================================
function padDefine(name, val, width) {
  width = width || 21;
  var s = '#define ' + name;
  while (s.length < 8 + width) s += ' ';
  return s + val;
}

function commentText(comment) {
  if (!comment) return '';
  // linkify http URLs
  return comment.replace(/(https?:\/\/[^\s)]+)/g, function(url) { return url; });
}

// Helper: extract title, info, items from section JSON arrays
// First element can be a string (title only) or object {title, info}
function getSectionMeta(dataArr) {
  var first = dataArr[0];
  if (typeof first === 'string') return { title: first, info: null, items: dataArr.slice(1) };
  if (typeof first === 'object' && first !== null && !Array.isArray(first)) {
    var title = first.title || first.name || '';
    var info = first.info || null;
    return { title: title, info: info, items: dataArr.slice(1) };
  }
  return { title: '', info: null, items: dataArr.slice(1) };
}

// Helper: linkify URLs in info text for innerHTML rendering
function sectionInfoHTML(info) {
  if (!info) return '';
  return info.replace(/(https?:\/\/[^\s)]+)/g, function(url) {
    return '<a href="' + url + '" target="_blank" rel="noopener">' + url + '</a>';
  });
}

// ============================================================
// Build the page: shared Builder box + one column per environment
// ============================================================
var gPreviewWired = false;

function buildPageWith(count) {
  var root = genEl('gen-root');
  root.innerHTML = '';
  gCols = [];
  gActiveCol = null;
  count = Math.max(1, count || 1);

  root.appendChild(buildBuilderSection());

  var wrap = document.createElement('div');
  wrap.id = 'env-columns';
  wrap.className = 'env-columns';
  root.appendChild(wrap);

  for (var i = 0; i < count; i++) addColumnDom(i);
  applyEnvMode();

  genEl('buttons-area2').style.display = 'flex';
  var localBtn = genEl('copy-local-btn');
  if (localBtn && isLocalPage()) localBtn.style.display = '';
  var localBtn2 = genEl('copy-local-btn-2');
  if (localBtn2 && isLocalPage()) localBtn2.style.display = '';

  if (!gPreviewWired) {
    document.addEventListener('input', schedulePreviewUpdate);
    document.addEventListener('change', schedulePreviewUpdate);
    gPreviewWired = true;
  }
}

// Builds a column and puts it at `position` in both #env-columns and gCols
function addColumnDom(position) {
  var wrap = genEl('env-columns');
  var at = Math.max(0, Math.min(position == null ? gCols.length : position, gCols.length));
  var col = { index: at, id: ++gColCount, boardData: null, boardEntry: null, root: null };
  var root = document.createElement('div');
  root.className = 'env-column';
  root.id = 'env-col-' + col.id;
  root.__col = col;
  col.root = root;
  wrap.insertBefore(root, wrap.children[at] || null);
  gCols.splice(at, 0, col);
  bindColEvents(col);

  withCol(col, function() {
    root.appendChild(buildNameSection(col));
    root.appendChild(buildBoardSection());
    root.appendChild(buildPinLegend());
    var spiDiv = document.createElement('div');
    spiDiv.id = 'spi-sections';
    root.appendChild(spiDiv);
    root.appendChild(buildSingleSelectSection(gData.display, 'display-section', 'dsp-sel', function() { onDisplayChange(); }));
    root.appendChild(buildSingleSelectSection(gData.audio, 'audio-section', 'aud-sel', function() { onAudioChange(); }));
    root.appendChild(buildCheckboxGroupSection(gData.input, 'input-section'));
    root.appendChild(buildCheckboxGroupSection(gData.peripherals, 'peripherals-section'));
    root.appendChild(buildDefaultsSection(col));
    root.appendChild(buildExtraDefinesSection());
    root.appendChild(buildPinWarning());
    root.appendChild(buildColumnPreview());
    onDisplayChange();
    onAudioChange();
  });
  return col;
}

// This column's pin count; invisible, not hidden, so it stays a grid item
function buildPinWarning() {
  var warn = document.createElement('div');
  warn.className = 'name-warning pin-warning invisible';
  warn.id = 'pin-warning';
  return warn;
}

// Every column ends with its own preview; multi mode shows it, single mode the global one
function buildColumnPreview() {
  var sec = makeSection('Pin Configuration Preview');
  sec.className = 'gen-section preview-section hidden';
  var pre = document.createElement('pre');
  pre.className = 'preview-text';
  sec.appendChild(pre);
  return sec;
}

function builderBoxVisible() {
  return _urlStarred || _urlAmp || _multiMode || builderNameValue() !== '' || updaterChecked();
}

function updaterBoxVisible() {
  return _urlStarred || updaterChecked();
}

// Page-level toggle: never scoped to a column, or only the clicked column's buttons change
function applyEnvMode() {
  withCol(null, applyEnvModeNow);
}

function applyEnvModeNow() {
  if (gCols.length > 1) _multiMode = true;
  var multi = _multiMode;
  var box = genEl('builder-section');
  if (box) box.classList.toggle('hidden', !builderBoxVisible());
  genAll('.updater-row').forEach(function(row) { row.classList.toggle('hidden', !updaterBoxVisible()); });
  // The row holds FIRMWARE_NAME; only the buttons come and go
  genAll('.env-add-btn').forEach(function(btn) { btn.classList.toggle('hidden', !multi); });
  genAll('.env-del-btn').forEach(function(btn) { btn.classList.toggle('hidden', !multi || gCols.length <= 1); });
  genAll('.env-move').forEach(function(row) { row.classList.toggle('hidden', !multi); });
  genAll('.defaults-nav').forEach(function(row) { row.classList.toggle('hidden', !multi); });
  genAll('.name-hint').forEach(function(row) { row.classList.toggle('hidden', !multi); });
  gCols.forEach(function(c, i) {
    var l = c.root.querySelector('.move-left');
    var r = c.root.querySelector('.move-right');
    if (l) l.classList.toggle('invisible', i === 0);
    if (r) r.classList.toggle('invisible', i === gCols.length - 1);
  });
  refreshDefaultsNav();
  var cols = genEl('env-columns');
  if (cols) {
    cols.classList.toggle('multi', multi);
    cols.style.setProperty('--env-count', String(gCols.length));
    cols.style.setProperty('--env-rows', String((gCols[0] && gCols[0].root.children.length) || 11));
  }
  var content = document.getElementById('content');
  if (content) content.classList.toggle('multi', multi);
  var preview = genEl('preview-section');
  if (preview) preview.classList.toggle('hidden', multi);
  document.querySelectorAll('.preview-section').forEach(function(sec) {
    sec.classList.toggle('hidden', !multi);
  });
  var singleRow = genEl('buttons-area2');
  var multiRow = genEl('multi-buttons-area');
  if (singleRow) singleRow.style.display = multi ? 'none' : 'flex';
  if (multiRow) multiRow.style.display = multi ? 'flex' : 'none';
  updateCloudBuildGate();
  validateNameFields();
}

// ============================================================
// Builder box: shared Builder Name + Enable Updater
// ============================================================
function buildBuilderSection() {
  var sec = makeSection('Builder Name',
    'Shared by every environment.');
  sec.id = 'builder-section';
  sec.classList.add('hidden');

  var row = document.createElement('div');
  row.className = 'ctrl-row';
  row.style.justifyContent = 'center';
  var cell = document.createElement('div');
  cell.className = 'ctrl-cell';
  var lbl = document.createElement('div');
  lbl.className = 'ctrl-label mandatory';
  lbl.textContent = 'Builder Name';
  var help = document.createElement('span');
  help.className = 'help-btn';
  help.textContent = '?';
  help.title = 'Help';
  help.onclick = function(e) {
    e.stopPropagation();
    showHelp('Builder Name', "the builder's folder name in builds folder, no spaces; writes the release FIRMWARE line in every environment");
  };
  lbl.appendChild(help);
  cell.appendChild(lbl);
  var inp = document.createElement('input');
  inp.type = 'text';
  inp.id = 'builder-name';
  inp.className = 'wide-text';
  inp.dataset.define = 'BUILDER_NAME';
  inp.dataset.type = 'text';
  inp.dataset.defaultVal = '';
  inp.addEventListener('input', onBuilderChanged);
  cell.appendChild(inp);
  row.appendChild(cell);
  sec.appendChild(row);

  var upRow = document.createElement('div');
  upRow.className = 'ctrl-row updater-row hidden';
  upRow.style.justifyContent = 'center';
  var upLbl = document.createElement('label');
  upLbl.className = 'opt-label';
  var upChk = document.createElement('input');
  upChk.type = 'checkbox';
  upChk.id = 'enable-updater';
  upChk.addEventListener('change', onBuilderChanged);
  var upTxt = document.createElement('span');
  upTxt.textContent = 'Enable Updater';
  var upHelp = document.createElement('span');
  upHelp.className = 'help-btn';
  upHelp.textContent = '?';
  upHelp.title = 'Help';
  upHelp.onclick = function(e) {
    e.preventDefault();
    e.stopPropagation();
    showHelp('Enable Updater', 'writes ENABLE_OTA_UPDATES and the OTA comment; needs a Builder Name');
  };
  upLbl.appendChild(upChk);
  upLbl.appendChild(upTxt);
  upLbl.appendChild(upHelp);
  upRow.appendChild(upLbl);
  sec.appendChild(upRow);

  var warn = document.createElement('div');
  warn.className = 'name-warning hidden';
  warn.id = 'builder-warning';
  sec.appendChild(warn);

  return sec;
}

function onBuilderChanged() {
  refreshBuilderVisibility();
  validateNameFields();
  schedulePreviewUpdate();
}

function refreshBuilderVisibility() {
  var box = genEl('builder-section');
  if (box) box.classList.toggle('hidden', !builderBoxVisible());
  genAll('.updater-row').forEach(function(row) { row.classList.toggle('hidden', !updaterBoxVisible()); });
}

// ============================================================
// Name section (per environment)
// ============================================================
function firmwareFileFields() {
  return [
    { define: 'FIRMWARE_NAME', type: 'text', optional: false, placeholder: FIRMWARE_NAME_DEFAULT,
      comment: "your ehRadio's name" }
  ];
}

function buildNameSection(col) {
  var sec = makeSection('Firmware File',
    'Give your build a name (or not).');

  var row = document.createElement('div');
  row.className = 'ctrl-row env-nav';

  var del = document.createElement('button');
  del.type = 'button';
  del.className = 'env-btn env-del-btn hidden';
  del.title = 'Remove this environment';
  del.textContent = '\u2212';
  del.onclick = function(e) {
    e.preventDefault();
    e.stopPropagation();
    removeEnvColumn(col);
  };
  row.appendChild(del);

  var cell = makeDefineCell(firmwareFileFields()[0], 'name', null, null);
  row.appendChild(cell);

  var add = document.createElement('button');
  add.type = 'button';
  add.className = 'env-btn env-add-btn';
  add.title = 'Add an environment (copies the User Defaults)';
  add.textContent = '+';
  add.onclick = function(e) {
    e.preventDefault();
    e.stopPropagation();
    addEnvColumn(col);
  };
  row.appendChild(add);

  sec.appendChild(row);

  // Reorder row: the unusable arrow keeps its space so "Move" stays centred
  var moveRow = document.createElement('div');
  moveRow.className = 'ctrl-row env-nav env-move hidden';
  var left = document.createElement('button');
  left.type = 'button';
  left.className = 'env-btn move-left';
  left.title = 'Move this environment left';
  left.textContent = '\u2190';
  left.onclick = function(e) {
    e.preventDefault();
    e.stopPropagation();
    moveEnvColumn(col, -1);
  };
  var moveLbl = document.createElement('span');
  moveLbl.className = 'env-btn-label';
  moveLbl.textContent = 'Move';
  var right = document.createElement('button');
  right.type = 'button';
  right.className = 'env-btn move-right';
  right.title = 'Move this environment right';
  right.textContent = '\u2192';
  right.onclick = function(e) {
    e.preventDefault();
    e.stopPropagation();
    moveEnvColumn(col, 1);
  };
  moveRow.appendChild(left);
  moveRow.appendChild(moveLbl);
  moveRow.appendChild(right);
  sec.appendChild(moveRow);

  var nameCtl = sec.querySelector('[data-define="FIRMWARE_NAME"]');
  if (nameCtl) {
    nameCtl.addEventListener('input', validateNameFields);
    nameCtl.addEventListener('keydown', function(e) {
      if (e.key !== 'Enter') return;
      e.preventDefault();
      tryImportColumn(col, nameCtl);
    });
  }

  var warn = document.createElement('div');
  warn.className = 'name-warning hidden';
  warn.id = 'name-warning';
  sec.appendChild(warn);

  // Multi mode only: the name box doubles as the link import field
  var hint = document.createElement('div');
  hint.className = 'name-hint hidden';
  hint.textContent = 'Paste a single-environment URL above and press enter to import it.';
  sec.appendChild(hint);

  return sec;
}

// ============================================================
// Board section
// ============================================================
function buildBoardSection() {
  var sec = makeSection('Board');
  sec.id = 'board-section';

  // Dropdown row
  var selRow = document.createElement('div');
  selRow.className = 'board-select-row';
  var lbl = document.createElement('label');
  lbl.htmlFor = 'board-sel';
  lbl.textContent = 'Select Board:';
  var sel = document.createElement('select');
  sel.id = 'board-sel';
  sel.className = 'wide';
  gData.boards.forEach(function(b, idx) {
    var opt = document.createElement('option');
    opt.value = idx;
    opt.textContent = b.name;
    sel.appendChild(opt);
  });
  sel.addEventListener('change', function() { onBoardChange(false); });
  selRow.appendChild(lbl);
  selRow.appendChild(sel);
  sec.appendChild(selRow);

  // Image area
  var imgArea = document.createElement('div');
  imgArea.id = 'board-image-area';
  sec.appendChild(imgArea);

  return sec;
}

// ============================================================
// Pin color legend — non-bordered help area between Board and SPI
// ============================================================
function buildPinLegend() {
  var wrap = document.createElement('div');
  wrap.className = 'pin-legend';
  wrap.id = 'pin-legend';

  var title = document.createElement('div');
  title.className = 'pin-legend-title';
  title.textContent = 'PIN COLOR LEGEND';
  wrap.appendChild(title);

  var items = [
    { label: 'Safe',   cls: 'pin-safe' },
    { label: 'Valid',  cls: 'pin-ok' },
    { label: 'EN/RST', cls: 'pin-en' },
    { label: 'I2C Reuse', cls: 'pin-i2c' },
    { label: 'Duplicate', cls: 'pin-dup' },
    { label: 'Invalid', cls: 'pin-error' }
  ];

  // Two rows of three
  for (var ri = 0; ri < 2; ri++) {
    var row = document.createElement('div');
    row.className = 'pin-legend-row';
    for (var ci = 0; ci < 3; ci++) {
      var idx = ri * 3 + ci;
      if (idx >= items.length) break;
      var it = items[idx];
      var box = document.createElement('span');
      box.className = 'pin-legend-box ' + it.cls;
      box.textContent = it.label;
      row.appendChild(box);
    }
    wrap.appendChild(row);
  }

  return wrap;
}

var gBoardCache = {};

function loadBoardFor(col, entry) {
  if (!entry) return Promise.resolve(null);
  if (gBoardCache[entry.file]) {
    col.boardData = gBoardCache[entry.file];
    col.boardEntry = entry;
    return Promise.resolve(col.boardData);
  }
  return fetchJSON(entry.file).then(function(data) {
    gBoardCache[entry.file] = data[0]; // boards json files are arrays with one item
    col.boardData = data[0];
    col.boardEntry = entry;
    return col.boardData;
  });
}

function onBoardChange(quiet) {
  var col = curCol();
  if (!col) return;
  var sel = genEl('board-sel');
  if (!sel) return;
  var boardEntry = gData.boards[parseInt(sel.value)];
  if (!boardEntry) return;

  loadBoardFor(col, boardEntry).then(function() {
    withCol(col, function() {
      updateBoardImageArea();
      updateSPISections();
      validateAllPins();
      updateAllResetButtons();
      if (!quiet) updatePreview();
    });
  }).catch(function(err) {
    console.error('Board file error:', err);
  });
}

function updateBoardImageArea() {
  var bd = curBoard();
  if (!bd) return;
  var area = genEl('board-image-area');
  area.innerHTML = '';

  if (bd.info) {
    var info = document.createElement('div');
    info.className = 'section-info';
    info.textContent = bd.info;
    area.appendChild(info);
  }

  if (bd.image) {
    var img = document.createElement('img');
    img.id = 'board-thumb';
    img.src = bd.image;
    img.alt = bd.name || 'Board';
    img.title = 'Click to zoom';
    img.onclick = function() { openZoom(bd.image); };
    area.appendChild(img);

    var hint = document.createElement('div');
    hint.className = 'board-click-hint';
    hint.textContent = 'click to zoom';
    area.appendChild(hint);
  }

  // Board links: "urls": [{ "Label": "https://..." }, ...] - one line per link
  var links = [];
  if (Array.isArray(bd.urls)) {
    bd.urls.forEach(function(entry) {
      if (!entry || typeof entry !== 'object') return;
      Object.keys(entry).forEach(function(label) {
        var href = String(entry[label] || '').trim();
        if (/^https?:\/\//i.test(href)) links.push({ label: label, href: href });
      });
    });
  } else if (typeof bd.url === 'string' && /^https?:\/\//i.test(bd.url)) {
    links.push({ label: 'click here for more information', href: bd.url });
  }
  if (links.length) {
    var linksDiv = document.createElement('div');
    linksDiv.className = 'board-url-links';
    links.forEach(function(l) {
      var a = document.createElement('a');
      a.href = l.href;
      a.target = '_blank';
      a.rel = 'noopener';
      a.className = 'board-url-link';
      a.textContent = l.label;
      linksDiv.appendChild(a);
    });
    area.appendChild(linksDiv);
  }

  // Reset-all-pins ↶ link (only if board has default_pins)
  if (bd.default_pins && bd.default_pins[0]) {
    var rstDiv = document.createElement('div');
    rstDiv.style.marginTop = '8px';
    rstDiv.style.textAlign = 'center';

    var rstBtn = document.createElement('span');
    rstBtn.className = 'bulk-reset-btn';
    rstBtn.textContent = '↶';
    rstBtn.title = 'Reset all to board defaults';
    rstBtn.onclick = function(e) {
      e.preventDefault();
      e.stopPropagation();
      resetPins();
    };

    var rstText = document.createElement('div');
    rstText.style.color = '#cc6666';
    rstText.style.fontSize = '1.1rem';
    rstText.style.marginTop = '4px';
    rstText.textContent = 'reset all to board defaults';

    rstDiv.appendChild(rstBtn);
    rstDiv.appendChild(rstText);
    area.appendChild(rstDiv);
  }
}

function updateSPISections() {
  var bd = curBoard();
  var container = genEl('spi-sections');

  // Snapshot current SPI state before clearing (preserve across board changes)
  var spiState = {};
  container.querySelectorAll('[id^="spi-chk-"]').forEach(function(chk) {
    var bus = chk.dataset.spiBus;
    spiState[bus] = { checked: chk.checked, pins: {} };
  });
  container.querySelectorAll('[id^="spi-pins-"] input[data-type="pin"]').forEach(function(inp) {
    var bus = inp.closest('[id^="spi-pins-"]');
    if (!bus) return;
    var busKey = bus.id.replace('spi-pins-', '');
    if (spiState[busKey]) {
      spiState[busKey].pins[inp.dataset.pin || inp.dataset.define] = inp.value;
    }
  });

  container.innerHTML = '';
  if (!bd || !bd.spi) return;

  var spiItems = gData.spi.slice(1); // skip header string
  spiItems.forEach(function(busObj) {
    var busKey = busObj.spi; // "A", "B", etc.
    if (!bd.spi.includes(busKey)) return; // skip if board doesn't have this bus

    var sec = makeSection(busObj.name);
    sec.id = 'spi-section-' + busKey;

    // Checkbox header — SPI buses are always treated as optional
    var header = document.createElement('div');
    header.className = 'check-item-header';
    header.style.marginBottom = '8px';
    var chk = document.createElement('input');
    chk.type = 'checkbox';
    chk.id = 'spi-chk-' + busKey;
    chk.dataset.spiBus = busKey;
    var nameLbl = document.createElement('span');
    nameLbl.className = 'item-name';
    nameLbl.textContent = busObj.name;
    header.appendChild(chk);
    header.appendChild(nameLbl);
    sec.appendChild(header);

    // Pins wrapper — hidden until checkbox is checked
    var pinsWrap = document.createElement('div');
    pinsWrap.id = 'spi-pins-' + busKey;
    pinsWrap.className = 'hidden';

    if (busObj.info) {
      var infoDiv = document.createElement('div');
      infoDiv.className = 'section-info';
      infoDiv.textContent = busObj.info;
      pinsWrap.appendChild(infoDiv);
    }

    var row = document.createElement('div');
    row.className = 'ctrl-row';
    busObj.pins.forEach(function(pinName) {
      var cell = makePinCell(pinName, null);
      row.appendChild(cell);
    });
    pinsWrap.appendChild(row);
    sec.appendChild(pinsWrap);
    container.appendChild(sec);

    // Toggle pin visibility on checkbox change
    chk.addEventListener('change', function() {
      if (chk.checked) {
        pinsWrap.classList.remove('hidden');
        nameLbl.style.color = '#fff';
      } else {
        pinsWrap.classList.add('hidden');
        nameLbl.style.color = '';
      }
      validateAllPins();
      updateAllResetButtons();
    });
    header.addEventListener('click', function(e) {
      if (e.target === chk) return;
      chk.checked = !chk.checked;
      chk.dispatchEvent(new Event('change'));
    });

    // Restore saved state for this bus (preserves across board changes)
    var saved = spiState[busKey];
    if (saved) {
      if (saved.checked) {
        chk.checked = true;
        pinsWrap.classList.remove('hidden');
        nameLbl.style.color = '#fff';
      }
      Object.keys(saved.pins).forEach(function(pn) {
        var pinEl = pinsWrap.querySelector('[data-pin="' + pn + '"]');
        if (pinEl) pinEl.value = saved.pins[pn];
      });
    }
  });

  // Update SPI selectors in display/audio/input/peripherals sections
  updateAllSpiSelectors();
}

function applyDefaultPins() {
  var bd = curBoard();
  if (!bd || !bd.default_pins || !bd.default_pins[0]) return;
  var defaults = bd.default_pins[0];
  Object.keys(defaults).forEach(function(pinName) {
    var els = genAll('[data-pin="' + pinName + '"]');
    els.forEach(function(el) {
      el.value = defaults[pinName];
    });
  });
}

// ============================================================
// Apply board default_selects (non-pin settings: sections, dropdowns, define values)
// Called before applyDefaultPins so section rebuilds happen before pin fill
// ============================================================
function applyDefaultSelects() {
  var bd = curBoard();
  if (!bd) return;

  // Process explicit default_selects if present
  if (bd.default_selects && bd.default_selects.length) {
    var selects = bd.default_selects;

    // First pass: strings — enable sections, select dropdown items
    selects.forEach(function(item) {
      if (typeof item === 'string') applyDefaultSelectString(item);
    });

    // Second pass: objects — set individual define values (after sections are built)
    selects.forEach(function(item) {
      if (typeof item === 'object' && item !== null && !Array.isArray(item)) {
        applyDefaultSelectObject(item);
      }
    });
  }

  // Auto-enable input/peripheral items whose pins appear in default_pins
  if (bd.default_pins && bd.default_pins[0]) {
    autoEnablePinnedItems();
  }
}

function applyDefaultSelectString(str) {
  // SPI bus checkbox (single uppercase letter, e.g. "A", "B")
  if (/^[A-Z]$/.test(str)) {
    var spiChk = genEl('spi-chk-' + str);
    if (spiChk) {
      spiChk.checked = true;
      var pinsWrap = genEl('spi-pins-' + str);
      if (pinsWrap) pinsWrap.classList.remove('hidden');
      var nl = spiChk.nextElementSibling;
      if (nl && nl.tagName === 'SPAN') nl.style.color = '#fff';
    }
    return;
  }

  // Display item (matches by item.define)
  var dspItems = gData.display.slice(1);
  var dspIdx = dspItems.findIndex(function(d) { return d.define === str; });
  if (dspIdx >= 0) {
    var dspSel = genEl('dsp-sel');
    if (dspSel && parseInt(dspSel.value) !== dspIdx) {
      dspSel.value = dspIdx;
      onDisplayChange();
    }
    return;
  }

  // Audio item (matches by item.define)
  var audItems = gData.audio.slice(1);
  var audIdx = audItems.findIndex(function(a) { return a.define === str; });
  if (audIdx >= 0) {
    var audSel = genEl('aud-sel');
    if (audSel && parseInt(audSel.value) !== audIdx) {
      audSel.value = audIdx;
      onAudioChange();
    }
    return;
  }

  // Input item (define, pins signature, then name)
  var inpIdx = findItemIndex(gData.input.slice(1), str);
  if (inpIdx >= 0) {
    revealCheckItem('input-section-item-' + inpIdx);
    return;
  }

  // Peripheral item (define, pins signature, then name)
  var perIdx = findItemIndex(gData.peripherals.slice(1), str);
  if (perIdx >= 0) {
    revealCheckItem('peripherals-section-item-' + perIdx);
    return;
  }
}

function revealCheckItem(itemId) {
  var chk = genEl(itemId + '-chk');
  if (!chk || chk.checked) return;
  chk.checked = true;
  var body = genEl(itemId + '-body');
  if (body && body.children.length > 0) {
    body.classList.remove('hidden');
    var nl = chk.nextElementSibling;
    if (nl && nl.tagName === 'SPAN') nl.style.color = '#fff';
  }
}

// Auto-enable input/peripheral items whose pins appear in board default_pins
function autoEnablePinnedItems() {
  var bd = curBoard();
  if (!bd || !bd.default_pins || !bd.default_pins[0]) return;
  var defaults = bd.default_pins[0];

  Object.keys(defaults).forEach(function(pinName) {
    // Check input items
    gData.input.slice(1).forEach(function(item, idx) {
      var pins = item.pins;
      if (!pins) return;
      if (typeof pins === 'string') pins = [pins];
      if (pins.indexOf(pinName) >= 0) {
        revealCheckItem('input-section-item-' + idx);
      }
    });

    // Check peripheral items
    gData.peripherals.slice(1).forEach(function(item, idx) {
      var pins = item.pins;
      if (!pins) return;
      if (typeof pins === 'string') pins = [pins];
      if (pins.indexOf(pinName) >= 0) {
        revealCheckItem('peripherals-section-item-' + idx);
      }
    });
  });
}

function applyDefaultSelectObject(obj) {
  Object.keys(obj).forEach(function(defName) {
    var val = obj[defName];

    // Optional sub-define checkbox (data-opt-for)
    var optChk = genOne('input[type="checkbox"][data-opt-for="' + defName + '"]');
    if (optChk) {
      var enable = (val !== false && val !== 'false');
      optChk.checked = enable;
      var ctrlCell = optChk.closest('.ctrl-cell');
      if (ctrlCell) {
        var innerDiv = ctrlCell.querySelector('div[id]');
        var lbl = ctrlCell.querySelector('.opt-label');
        if (innerDiv) innerDiv.classList[enable ? 'remove' : 'add']('hidden');
        if (lbl) lbl.classList[enable ? 'add' : 'remove']('checked');
        if (!enable) {
          ctrlCell.querySelectorAll('input[type="checkbox"][data-type="flag"]').forEach(function(flagChk) {
            flagChk.checked = false;
          });
        }
      }
      if (!enable) return; // explicitly disabled — nothing more to do
      // Fall through to set the control value below
    }

    // Default item checkbox (data-def-item)
    var defChk = genOne('input[type="checkbox"][data-def-item="' + defName + '"]');
    if (defChk) {
      var enable2 = (val !== false && val !== 'false');
      defChk.checked = enable2;
      var defItem = defChk.closest('.default-item');
      if (defItem) {
        var defCtrl = defItem.querySelector('.default-item-ctrl');
        if (defCtrl) defCtrl.classList[enable2 ? 'remove' : 'add']('hidden');
        var defLbl = defChk.nextElementSibling;
        if (defLbl) defLbl.style.color = enable2 ? '#fff' : '';
      }
      if (!enable2) return; // explicitly disabled — nothing more to do
      // Fall through to set the control value below
    }

    // Generic control: find all elements with matching data-define
    var controls = genAll('[data-define="' + defName + '"]');
    controls.forEach(function(ctrl) {
      if (ctrl.tagName === 'SELECT') {
        ctrl.value = String(val);
      } else if (ctrl.type === 'radio') {
        ctrl.checked = (ctrl.value === String(val));
      } else if (ctrl.type === 'checkbox') {
        ctrl.checked = (val === true || val === 'true');
      } else {
        ctrl.value = val;
      }
    });
  });
}

// ============================================================
// Reset buttons (↶) — show for pins+selects that have board defaults
// ============================================================
function updateAllResetButtons() {
  var bd = curBoard();
  var pinDefaults = (bd && bd.default_pins && bd.default_pins[0]) ? bd.default_pins[0] : null;
  var selectDefaults = getSelectDefaults();

  // 1. Pin inputs — show ↶ if pin name is in default_pins
  var allPinInputs = genAll('input[data-type="pin"]');
  allPinInputs.forEach(function(inp) {
    var pinName = inp.dataset.pin || inp.dataset.define;
    var rstBtn = findRstBtn(inp);
    if (!pinName || !rstBtn) return;

    if (pinDefaults && pinDefaults.hasOwnProperty(pinName)) {
      rstBtn.classList.remove('hidden');
      rstBtn.onclick = function(e) {
        e.preventDefault(); e.stopPropagation();
        inp.value = pinDefaults[pinName];
        validateAllPins();
        updatePreview();
      };
    } else {
      rstBtn.classList.add('hidden');
      rstBtn.onclick = null;
    }
  });

  // 2. All controls from default_selects object (pins + non-pins)
  if (selectDefaults) {
    Object.keys(selectDefaults).forEach(function(defName) {
      var val = selectDefaults[defName];
      var controls = genAll('[data-define="' + defName + '"]');
      controls.forEach(function(ctrl) {
        var rstBtn = findRstBtn(ctrl);
        if (!rstBtn) return;
        rstBtn.classList.remove('hidden');
        rstBtn.onclick = function(e) {
          e.preventDefault(); e.stopPropagation();
          setSingleControlValue(defName, val);
          validateAllPins();
          updatePreview();
        };
      });
    });
  }
}

// Extract the merged object from default_selects array
function getSelectDefaults() {
  var bd = curBoard();
  if (!bd || !bd.default_selects || !bd.default_selects.length) return null;
  var merged = {};
  bd.default_selects.forEach(function(item) {
    if (typeof item === 'object' && item !== null && !Array.isArray(item)) {
      Object.assign(merged, item);
    }
  });
  return Object.keys(merged).length ? merged : null;
}

// Find the ↶ button associated with a control element
function findRstBtn(ctrl) {
  // Try parent node first (flex row wrapper for default items & define cells)
  var parent = ctrl.parentNode;
  if (parent) {
    var btn = parent.querySelector('.pin-reset-btn');
    if (btn) return btn;
  }
  // Fall back: search .ctrl-cell ancestor
  var cell = ctrl.closest('.ctrl-cell');
  if (cell) {
    var btn2 = cell.querySelector('.pin-reset-btn');
    if (btn2) return btn2;
  }
  return null;
}

// Set a single control's value (used by individual ↶ buttons)
function setSingleControlValue(defName, val) {
  // Optional sub-define checkbox
  var optChk = genOne('input[type="checkbox"][data-opt-for="' + defName + '"]');
  if (optChk && !optChk.checked) {
    optChk.checked = true;
    var ctrlCell = optChk.closest('.ctrl-cell');
    if (ctrlCell) {
      var innerDiv = ctrlCell.querySelector('div[id]');
      var lbl = ctrlCell.querySelector('.opt-label');
      if (innerDiv) innerDiv.classList.remove('hidden');
      if (lbl) lbl.classList.add('checked');
    }
  }
  // Default item checkbox
  var defChk = genOne('input[type="checkbox"][data-def-item="' + defName + '"]');
  if (defChk && !defChk.checked) {
    defChk.checked = true;
    var defItem = defChk.closest('.default-item');
    if (defItem) {
      var defCtrl = defItem.querySelector('.default-item-ctrl');
      if (defCtrl) defCtrl.classList.remove('hidden');
      var defLbl = defChk.nextElementSibling;
      if (defLbl) defLbl.style.color = '#fff';
    }
  }
  // Set the control value
  var controls = genAll('[data-define="' + defName + '"]');
  controls.forEach(function(ctrl) {
    if (ctrl.tagName === 'SELECT') {
      ctrl.value = String(val);
    } else if (ctrl.type === 'radio') {
      ctrl.checked = (ctrl.value === String(val));
    } else if (ctrl.type === 'checkbox') {
      ctrl.checked = (val === true || val === 'true');
    } else {
      ctrl.value = val;
    }
  });
}

// ============================================================
// SPI selector helpers
// ============================================================
function getAvailableBuses() {
  var bd = curBoard();
  if (!bd || !bd.spi) return ['A'];
  return bd.spi;
}

function makeSpiSelect(defName, defObj, scopeId) {
  var id = uid('spi');
  var buses = getAvailableBuses();
  // Default: last listed bus (usually 'B' if available, else 'A')
  var defaultBus = buses[buses.length - 1];
  var sel = document.createElement('select');
  sel.id = id;
  sel.className = 'narrow';
  sel.dataset.define = defName;
  sel.dataset.type = 'spi';
  sel.dataset.scope = scopeId || '';
  sel.dataset.defaultVal = defaultBus;
  buses.forEach(function(b) {
    var opt = document.createElement('option');
    opt.value = b;
    opt.textContent = b + (b === defaultBus ? ' (default)' : '');
    if (b === defaultBus) opt.selected = true;
    sel.appendChild(opt);
  });
  return sel;
}

function updateAllSpiSelectors() {
  var buses = getAvailableBuses();
  var defaultBus = buses[buses.length - 1];
  var sels = genAll('select[data-type="spi"]');
  sels.forEach(function(sel) {
    var current = sel.value;
    sel.innerHTML = '';
    buses.forEach(function(b) {
      var opt = document.createElement('option');
      opt.value = b;
      opt.textContent = b;
      sel.appendChild(opt);
    });
    // Try to preserve current value; fall back to default
    if (buses.includes(current)) {
      sel.value = current;
    } else {
      sel.value = defaultBus;
    }
  });
}

// ============================================================
// Build a single-select section (Display / Audio)
// ============================================================
function buildSingleSelectSection(dataArr, secId, selId, onChangeFn) {
  var meta = getSectionMeta(dataArr);
  var items = meta.items;

  var sec = makeSection(meta.title || 'Section', meta.info);
  sec.id = secId;

  var selRow = document.createElement('div');
  selRow.className = 'select-row';
  var sel = document.createElement('select');
  sel.id = selId;
  sel.className = 'wide';
  items.forEach(function(item, idx) {
    var opt = document.createElement('option');
    opt.value = idx;
    opt.textContent = item.name;
    sel.appendChild(opt);
  });
  sel.addEventListener('change', onChangeFn);
  selRow.appendChild(sel);
  sec.appendChild(selRow);

  var detailDiv = document.createElement('div');
  detailDiv.id = secId + '-detail';
  sec.appendChild(detailDiv);

  return sec;
}

function onDisplayChange() {
  var sel = genEl('dsp-sel');
  if (!sel) return;
  var items = gData.display.slice(1);
  var item = items[parseInt(sel.value)];
  if (!item) return;

  var detail = genEl('display-section-detail');
  detail.innerHTML = '';

  if (item.info) {
    var infoDiv = document.createElement('div');
    infoDiv.className = 'section-info';
    infoDiv.textContent = item.info;
    detail.appendChild(infoDiv);
  }
  renderItemDetail(detail, item, 'display');
  updateAllResetButtons();
}

function onAudioChange() {
  var sel = genEl('aud-sel');
  if (!sel) return;
  var items = gData.audio.slice(1);
  var item = items[parseInt(sel.value)];
  if (!item) return;

  var detail = genEl('audio-section-detail');
  detail.innerHTML = '';

  if (item.info) {
    var infoDiv = document.createElement('div');
    infoDiv.className = 'section-info';
    infoDiv.textContent = item.info;
    detail.appendChild(infoDiv);
  }
  renderItemDetail(detail, item, 'audio');
  updateAllResetButtons();
}

// ============================================================
// Render item detail (pins + defines) - used by display, audio, check-items
// ============================================================
function renderItemDetail(container, item, scopeId) {
  if (!item) return;

  // Pins row (mandatory)
  var pins = item.pins;
  if (pins) {
    if (typeof pins === 'string') pins = [pins];
    var pinRow = document.createElement('div');
    pinRow.className = 'ctrl-row';
    pins.forEach(function(pinName) {
      pinRow.appendChild(makePinCell(pinName, scopeId));
    });
    container.appendChild(pinRow);
  }

  // Defines (optional or mandatory based on "optional" flag)
  if (item.defines) {
    renderDefines(container, item.defines, scopeId);
  }
}

function renderDefines(container, defines, scopeId) {
  // Group: mandatory (no checkbox) in one flex row, optional (checkbox) mixed in
  // We build rows: each define is a cell, up to 3 per row
  var row = document.createElement('div');
  row.className = 'ctrl-row';
  var cellCount = 0;

  defines.forEach(function(def) {
    // flag with optional:false -> no UI, always output
    if (def.type === 'flag' && def.optional === false) {
      // no UI cell needed
      return;
    }

    var cell = makeDefineCell(def, scopeId, null, null);
    row.appendChild(cell);
    cellCount++;

    if (cellCount % 3 === 0) {
      container.appendChild(row);
      row = document.createElement('div');
      row.className = 'ctrl-row';
    }
  });
  if (row.children.length > 0) container.appendChild(row);
}

// ============================================================
// Make a define cell (with or without optional checkbox)
// ============================================================
function makeDefineCell(def, scopeId, extraClass, parentCheckId) {
  var cell = document.createElement('div');
  cell.className = 'ctrl-cell' + (extraClass ? ' ' + extraClass : '');

  var isOptional = (def.optional !== false); // default: optional
  if (def.type === 'spi') isOptional = false; // spi selectors are always mandatory
  var defName = def.define;

  if (isOptional) {
    // Checkbox label row
    var lbl = document.createElement('label');
    lbl.className = 'opt-label';
    var chk = document.createElement('input');
    chk.type = 'checkbox';
    chk.dataset.optFor = defName;
    var nameSpan = document.createElement('span');
    nameSpan.textContent = def.label || defName;
    lbl.appendChild(chk);
    lbl.appendChild(nameSpan);
    if (def.comment) {
      var helpBtn = document.createElement('span');
      helpBtn.className = 'help-btn';
      helpBtn.textContent = '?';
      helpBtn.title = 'Help';
      helpBtn.onclick = function(e) { e.preventDefault(); e.stopPropagation(); showHelp(def.label || defName, def.comment); };
      lbl.appendChild(helpBtn);
    }
    cell.appendChild(lbl);

    // Control div (hidden until checkbox checked)
    var ctrlDiv = document.createElement('div');
    ctrlDiv.id = uid('ctrl');
    ctrlDiv.className = 'hidden';
    // Flex row for control + ↶
    var ctrlRow = document.createElement('div');
    ctrlRow.style.display = 'flex';
    ctrlRow.style.alignItems = 'center';
    ctrlRow.style.gap = '2px';
    var ctrlWidget = makeControl(def, scopeId);
    ctrlRow.appendChild(ctrlWidget);
    var rstBtn3 = document.createElement('span');
    rstBtn3.className = 'pin-reset-btn hidden';
    rstBtn3.textContent = '↶';
    rstBtn3.title = 'Reset to default';
    ctrlRow.appendChild(rstBtn3);
    ctrlDiv.appendChild(ctrlRow);
    cell.appendChild(ctrlDiv);

    chk.addEventListener('change', function() {
      if (chk.checked) {
        ctrlDiv.classList.remove('hidden');
        lbl.classList.add('checked');
      } else {
        ctrlDiv.classList.add('hidden');
        lbl.classList.remove('checked');
      }
      validateAllPins();
    });
  } else {
    // Mandatory - just label + control
    var lblDiv = document.createElement('div');
    lblDiv.className = 'ctrl-label mandatory';
    lblDiv.textContent = def.label || defName;
    if (def.comment) {
      var helpBtn2 = document.createElement('span');
      helpBtn2.className = 'help-btn';
      helpBtn2.textContent = '?';
      helpBtn2.onclick = function(e) { e.stopPropagation(); showHelp(def.label || defName, def.comment); };
      lblDiv.appendChild(helpBtn2);
    }
    cell.appendChild(lblDiv);
    // Flex row for control + ↶
    var ctrlRow2 = document.createElement('div');
    ctrlRow2.style.display = 'flex';
    ctrlRow2.style.alignItems = 'center';
    ctrlRow2.style.gap = '2px';
    var ctrlWidget2 = makeControl(def, scopeId);
    ctrlRow2.appendChild(ctrlWidget2);
    var rstBtn4 = document.createElement('span');
    rstBtn4.className = 'pin-reset-btn hidden';
    rstBtn4.textContent = '↶';
    rstBtn4.title = 'Reset to default';
    ctrlRow2.appendChild(rstBtn4);
    cell.appendChild(ctrlRow2);
  }

  return cell;
}

// ============================================================
// Make a pin cell (always mandatory)
// ============================================================
function makePinCell(pinName, scopeId) {
  var cell = document.createElement('div');
  cell.className = 'ctrl-cell';

  var lbl = document.createElement('div');
  lbl.className = 'ctrl-label mandatory';
  lbl.textContent = pinName;
  cell.appendChild(lbl);

  // Row for input + ↶ reset button
  var row = document.createElement('div');
  row.style.display = 'flex';
  row.style.alignItems = 'center';
  row.style.gap = '2px';

  var inp = document.createElement('input');
  inp.type = 'number';
  inp.value = '';
  inp.dataset.pin = pinName;
  inp.dataset.scope = scopeId || '';
  inp.dataset.define = pinName;
  inp.dataset.type = 'pin';
  inp.dataset.defaultVal = ''; // top-level pins have no JSON default
  inp.addEventListener('input', function() { validateAllPins(); });
  row.appendChild(inp);

  var rstBtn = document.createElement('span');
  rstBtn.className = 'pin-reset-btn hidden';
  rstBtn.textContent = '↶';
  rstBtn.title = 'Reset to board default';
  row.appendChild(rstBtn);

  cell.appendChild(row);
  return cell;
}

// ============================================================
// Make the actual control widget for a define
// ============================================================
function makeControl(def, scopeId) {
  var type = def.type;
  var defVal = (def.default !== undefined) ? def.default : '';

  if (type === 'pin') {
    var inp = document.createElement('input');
    inp.type = 'number';
    inp.value = defVal !== '' ? String(defVal) : '';
    inp.dataset.define = def.define;
    inp.dataset.type = 'pin';
    inp.dataset.scope = scopeId || '';
    inp.dataset.pin = def.define;
    inp.dataset.defaultVal = defVal !== '' ? String(defVal) : ''; // JSON default for reset
    inp.addEventListener('input', function() { validateAllPins(); });
    return inp;

  } else if (type === 'numeric') {
    var inp2 = document.createElement('input');
    inp2.type = 'number';
    inp2.value = defVal !== '' ? defVal : 0;
    if (def.min !== undefined) inp2.min = def.min;
    if (def.max !== undefined) inp2.max = def.max;
    inp2.dataset.define = def.define;
    inp2.dataset.type = 'numeric';
    inp2.dataset.scope = scopeId || '';
    inp2.dataset.defaultVal = String(inp2.value);   // JSON default, kept for the board reset
    return inp2;

  } else if (type === 'text') {
    var inp3 = document.createElement('input');
    inp3.type = 'text';
    inp3.value = defVal !== '' ? defVal : '';
    inp3.className = 'wide-text';
    if (def.placeholder) inp3.placeholder = def.placeholder;
    inp3.dataset.define = def.define;
    inp3.dataset.type = 'text';
    inp3.dataset.scope = scopeId || '';
    inp3.dataset.defaultVal = String(inp3.value);
    return inp3;

  } else if (type === 'boolean') {
    return makeBooleanControl(def, scopeId);

  } else if (type === 'enum' || type === 'char') {
    var sel = document.createElement('select');
    var opts = Array.isArray(def.options) ? def.options : [def.options];
    opts.forEach(function(o) {
      var opt = document.createElement('option');
      opt.value = o;
      opt.textContent = o + (o === defVal ? ' (default)' : '');
      if (o === defVal) opt.selected = true;
      sel.appendChild(opt);
    });
    sel.dataset.define = def.define;
    sel.dataset.type = type;
    sel.dataset.scope = scopeId || '';
    sel.dataset.defaultVal = String(sel.value);
    return sel;

  } else if (type === 'spi') {
    return makeSpiSelect(def.define, def, scopeId);

  } else if (type === 'flag') {
    // For optional flags: show a simple checkbox labelled "include"
    var chkDiv = document.createElement('div');
    chkDiv.style.textAlign = 'center';
    var flagChk = document.createElement('input');
    flagChk.type = 'checkbox';
    flagChk.dataset.define = def.define;
    flagChk.dataset.type = 'flag';
    flagChk.dataset.scope = scopeId || '';
    chkDiv.appendChild(flagChk);
    return chkDiv;

  } else if (type === 'define') {
    // bare define - show as read-only
    var span = document.createElement('span');
    span.textContent = def.define;
    span.style.color = '#888';
    span.style.fontSize = '12px';
    span.style.fontFamily = 'Courier New, monospace';
    return span;
  }

  // Fallback: text input
  var fallback = document.createElement('input');
  fallback.type = 'text';
  fallback.value = String(defVal);
  fallback.dataset.define = def.define;
  fallback.dataset.scope = scopeId || '';
  return fallback;
}

function makeBooleanControl(def, scopeId) {
  var wrap = document.createElement('div');
  wrap.className = 'radio-pair';
  var name = uid('bool');
  var defVal = (def.default !== undefined) ? def.default : true;
  var defStr = String(defVal);

  ['true', 'false'].forEach(function(v) {
    var lbl = document.createElement('label');
    var rad = document.createElement('input');
    rad.type = 'radio';
    rad.name = name;
    rad.value = v;
    rad.dataset.define = def.define;
    rad.dataset.type = 'boolean';
    rad.dataset.scope = scopeId || '';
    rad.dataset.defaultVal = defStr;
    if (v === defStr) rad.checked = true;
    lbl.appendChild(rad);
    lbl.appendChild(document.createTextNode(' ' + v + (v === defStr ? ' (default)' : '')));
    wrap.appendChild(lbl);
  });
  return wrap;
}

// ============================================================
// Checkbox group sections (Input, Peripherals)
// ============================================================
function buildCheckboxGroupSection(dataArr, secId) {
  var meta = getSectionMeta(dataArr);
  var items = meta.items;

  var sec = makeSection(meta.title || 'Section', meta.info);
  sec.id = secId;

  items.forEach(function(item, idx) {
    var itemId = secId + '-item-' + idx;
    var div = document.createElement('div');
    div.className = 'check-item';
    div.id = itemId;

    // Header with checkbox
    var header = document.createElement('div');
    header.className = 'check-item-header';
    var chk = document.createElement('input');
    chk.type = 'checkbox';
    chk.id = itemId + '-chk';
    chk.dataset.itemId = itemId;

    var nameLbl = document.createElement('span');
    nameLbl.className = 'item-name';
    nameLbl.textContent = item.name;

    header.appendChild(chk);
    header.appendChild(nameLbl);

    // Help button if item has a top-level comment
    if (item.comment) {
      (function(def, cmt) {
        var hBtn = document.createElement('span');
        hBtn.className = 'help-btn';
        hBtn.textContent = '?';
        hBtn.style.marginLeft = '6px';
        hBtn.onclick = function(e) { e.stopPropagation(); showHelp(def, cmt); };
        header.appendChild(hBtn);
      })(item.define || item.name, item.comment);
    }

    div.appendChild(header);

    // Body (hidden by default)
    var body = document.createElement('div');
    body.className = 'check-item-body hidden';
    body.id = itemId + '-body';

    // Optional info note at top of body
    if (item.info) {
      var infoEl = document.createElement('div');
      infoEl.className = 'section-info';
      infoEl.textContent = item.info;
      body.appendChild(infoEl);
    }

    renderItemDetail(body, item, itemId);

    div.appendChild(body);
    sec.appendChild(div);

    // If body has no content, don't try to show/hide it — just update name color
    var hasBody = body.children.length > 0;
    header.addEventListener('click', function(e) {
      if (e.target === chk) return; // let checkbox handle itself
      chk.checked = !chk.checked;
      if (hasBody) {
        toggleCheckItemBody(chk, body);
      } else {
        var nl = chk.nextElementSibling;
        if (nl && nl.tagName === 'SPAN') nl.style.color = chk.checked ? '#fff' : '';
        validateAllPins();
      }
    });
    chk.addEventListener('change', function() {
      if (hasBody) {
        toggleCheckItemBody(chk, body);
      } else {
        var nl = chk.nextElementSibling;
        if (nl && nl.tagName === 'SPAN') nl.style.color = chk.checked ? '#fff' : '';
        validateAllPins();
      }
    });
  });

  return sec;
}

function toggleCheckItemBody(chk, body) {
  if (chk.checked) {
    body.classList.remove('hidden');
    var nameEl = chk.nextElementSibling;
    if (nameEl) nameEl.style.color = '#fff';
  } else {
    body.classList.add('hidden');
    var nameEl2 = chk.nextElementSibling;
    if (nameEl2) nameEl2.style.color = '';
  }
  validateAllPins();
  updateAllResetButtons();
}
// ============================================================

// User Defaults section
// ============================================================
function buildDefaultsSection(col) {
  var meta = getSectionMeta(gData.defaults);
  var items = meta.items;

  var sec = makeSection(meta.title || 'User Defaults', meta.info);
  sec.id = 'defaults-section';

  // Copy All / Paste All: multi mode only, one page-local stash shared by every column
  var defaultsNav = document.createElement('div');
  defaultsNav.className = 'ctrl-row defaults-nav hidden';
  var copyGroup = document.createElement('span');
  copyGroup.className = 'defaults-group';
  var copyBtn = document.createElement('button');
  copyBtn.type = 'button';
  copyBtn.className = 'env-btn defaults-copy';
  copyBtn.title = 'Copy all User Defaults';
  copyBtn.textContent = '\uD83D\uDDD0';   // the copy glyph webui_tool.html uses
  copyBtn.onclick = function(e) {
    e.preventDefault();
    e.stopPropagation();
    copyDefaults(col);
  };
  var copyLbl = document.createElement('span');
  copyLbl.className = 'env-btn-label';
  copyLbl.textContent = 'Copy All';
  copyGroup.appendChild(copyBtn);
  copyGroup.appendChild(copyLbl);
  var pasteGroup = document.createElement('span');
  pasteGroup.className = 'defaults-group defaults-paste-group';
  var pasteBtn = document.createElement('button');
  pasteBtn.type = 'button';
  pasteBtn.className = 'env-btn defaults-paste';
  pasteBtn.title = 'Paste all User Defaults';
  pasteBtn.textContent = '\u21A7';
  pasteBtn.onclick = function(e) {
    e.preventDefault();
    e.stopPropagation();
    pasteDefaults(col);
  };
  var pasteLbl = document.createElement('span');
  pasteLbl.className = 'env-btn-label';
  pasteLbl.textContent = 'Paste All';
  pasteGroup.appendChild(pasteBtn);
  pasteGroup.appendChild(pasteLbl);
  defaultsNav.appendChild(copyGroup);
  defaultsNav.appendChild(pasteGroup);
  sec.appendChild(defaultsNav);

  items.forEach(function(item) {
    // Locale select — render complex dropdown from gData.locale
    if (item.type === 'locale_select') {
      var locales = gData.locale.slice(1);
      var lDiv = document.createElement('div');
      lDiv.className = 'default-item';
      var lHdr = document.createElement('div');
      lHdr.className = 'default-item-header';
      var lChk = document.createElement('input');
      lChk.type = 'checkbox'; lChk.id = 'locale-chk'; lChk.dataset.defItem = item.define;
      var lLbl = document.createElement('span');
      lLbl.className = 'item-name'; lLbl.textContent = item.name;
      lHdr.appendChild(lChk); lHdr.appendChild(lLbl);
      lDiv.appendChild(lHdr);
      var lCtrl = document.createElement('div');
      lCtrl.className = 'default-item-ctrl hidden'; lCtrl.id = 'locale-ctrl';
      lCtrl.style.marginTop = '10px'; lCtrl.style.textAlign = 'center';
      var lSel = document.createElement('select');
      lSel.id = 'locale-sel'; lSel.className = 'wide';
      lSel.dataset.define = item.define;
      locales.forEach(function(loc) {
        var opt = document.createElement('option');
        opt.value = loc.locale_code;
        var parts = [loc.locale_code];
        if (loc.locale) parts.push(loc.locale);
        if (loc.locale_en) parts.push(loc.locale_en);
        opt.textContent = parts.join(' - ');
        lSel.appendChild(opt);
      });
      lCtrl.appendChild(lSel); lDiv.appendChild(lCtrl);
      lChk.addEventListener('change', function() {
        if (lChk.checked) { lCtrl.classList.remove('hidden'); lLbl.style.color = '#fff'; }
        else { lCtrl.classList.add('hidden'); lLbl.style.color = ''; }
      });
      lHdr.addEventListener('click', function(e) { if (e.target === lChk) return; lChk.checked = !lChk.checked; lChk.dispatchEvent(new Event('change')); });
      sec.appendChild(lDiv);
      return;
    }

    // Timezone select — render complex dropdown from gData.timezones
    if (item.type === 'timezone_select') {
      var tzKeys = Object.keys(gData.timezones);
      var tDiv = document.createElement('div');
      tDiv.className = 'default-item';
      var tHdr = document.createElement('div');
      tHdr.className = 'default-item-header';
      var tChk = document.createElement('input');
      tChk.type = 'checkbox'; tChk.id = 'tz-chk'; tChk.dataset.defItem = item.define;
      var tLbl = document.createElement('span');
      tLbl.className = 'item-name'; tLbl.textContent = item.name;
      tHdr.appendChild(tChk); tHdr.appendChild(tLbl);
      tDiv.appendChild(tHdr);
      var tCtrl = document.createElement('div');
      tCtrl.className = 'default-item-ctrl hidden'; tCtrl.id = 'tz-ctrl';
      tCtrl.style.marginTop = '10px'; tCtrl.style.textAlign = 'center';
      var tSel = document.createElement('select');
      tSel.id = 'tz-sel'; tSel.className = 'wide';
      tSel.dataset.define = item.define;
      tzKeys.forEach(function(tz) {
        var opt = document.createElement('option');
        opt.value = tz; opt.textContent = tz;
        tSel.appendChild(opt);
      });
      tCtrl.appendChild(tSel); tDiv.appendChild(tCtrl);
      tChk.addEventListener('change', function() {
        if (tChk.checked) { tCtrl.classList.remove('hidden'); tLbl.style.color = '#fff'; }
        else { tCtrl.classList.add('hidden'); tLbl.style.color = ''; }
      });
      tHdr.addEventListener('click', function(e) { if (e.target === tChk) return; tChk.checked = !tChk.checked; tChk.dispatchEvent(new Event('change')); });
      sec.appendChild(tDiv);
      return;
    }

    var div = document.createElement('div');
    div.className = 'default-item';

    var header = document.createElement('div');
    header.className = 'default-item-header';
    var chk = document.createElement('input');
    chk.type = 'checkbox';
    chk.id = uid('def');
    chk.dataset.defItem = item.define;

    var lbl = document.createElement('span');
    lbl.className = 'item-name';
    lbl.textContent = item.name;
    header.appendChild(chk);
    header.appendChild(lbl);

    // Help button if comment
    if (item.comment) {
      var helpBtn = document.createElement('span');
      helpBtn.className = 'help-btn';
      helpBtn.textContent = '?';
      helpBtn.onclick = function(e) { e.stopPropagation(); showHelp(item.define, item.comment); };
      helpBtn.style.marginLeft = '6px';
      header.appendChild(helpBtn);
    }

    div.appendChild(header);

    if (item.type !== 'flag') {
      // Non-flag items: create a collapsible control div with ↶
      var ctrlDiv = document.createElement('div');
      ctrlDiv.className = 'default-item-ctrl hidden';
      ctrlDiv.id = uid('defctrl');

      // Info hint text (revealed when checkbox is checked, like peripherals check-items)
      if (item.info) {
        var infoDiv = document.createElement('div');
        infoDiv.className = 'section-info';
        infoDiv.textContent = item.info;
        ctrlDiv.appendChild(infoDiv);
      }

      var defCtrlRow = document.createElement('div');
      defCtrlRow.style.display = 'flex';
      defCtrlRow.style.alignItems = 'center';
      defCtrlRow.style.justifyContent = 'center';
      defCtrlRow.style.gap = '2px';
      defCtrlRow.appendChild(makeControl(item, 'defaults'));
      var defRstBtn = document.createElement('span');
      defRstBtn.className = 'pin-reset-btn hidden';
      defRstBtn.textContent = '↶';
      defRstBtn.title = 'Reset to default';
      defCtrlRow.appendChild(defRstBtn);
      ctrlDiv.appendChild(defCtrlRow);
      div.appendChild(ctrlDiv);

      chk.addEventListener('change', function() {
        ctrlDiv.classList[chk.checked ? 'remove' : 'add']('hidden');
        lbl.style.color = chk.checked ? '#fff' : '';
      });
    } else {
      // flag type: the top-level checkbox IS the toggle, no child control needed
      chk.addEventListener('change', function() {
        lbl.style.color = chk.checked ? '#fff' : '';
      });
    }

    sec.appendChild(div);

    header.addEventListener('click', function(e) {
      if (e.target === chk) return;
      chk.checked = !chk.checked;
      chk.dispatchEvent(new Event('change'));
    });
  });

  return sec;
}
// ============================================================

// Extra custom text section
// ============================================================
function buildExtraDefinesSection() {
  var sec = makeSection('Custom Extras for myoptions.h');
  sec.id = 'extra-defines-section';

  var header = document.createElement('div');
  header.className = 'default-item-header';
  var chk = document.createElement('input');
  chk.type = 'checkbox';
  chk.id = 'extra-defines-chk';
  var lbl = document.createElement('span');
  lbl.className = 'item-name';
  lbl.textContent = 'Extra';
  header.appendChild(chk);
  header.appendChild(lbl);

  var ctrlDiv = document.createElement('div');
  ctrlDiv.id = 'extra-defines-ctrl';
  ctrlDiv.className = 'hidden';
  ctrlDiv.style.marginTop = '10px';
  ctrlDiv.style.textAlign = 'center';

  var ta = document.createElement('textarea');
  ta.id = 'extra-defines-text';
  ta.className = 'extra-defines-text';
  ta.placeholder = '#define SOME_OPTION true';
  ctrlDiv.appendChild(ta);

  sec.appendChild(header);
  sec.appendChild(ctrlDiv);

  chk.addEventListener('change', function() {
    if (chk.checked) {
      ctrlDiv.classList.remove('hidden');
      lbl.style.color = '#fff';
    } else {
      ctrlDiv.classList.add('hidden');
      lbl.style.color = '';
    }
  });
  header.addEventListener('click', function(e) {
    if (e.target === chk) return;
    chk.checked = !chk.checked;
    chk.dispatchEvent(new Event('change'));
  });

  return sec;
}

// ============================================================
// Section factory
// ============================================================
function makeSection(title, info) {
  var sec = document.createElement('div');
  sec.className = 'gen-section';
  var titleDiv = document.createElement('div');
  titleDiv.className = 'gen-section-title';
  var span = document.createElement('span');
  span.textContent = title;
  titleDiv.appendChild(span);
  sec.appendChild(titleDiv);
  // Optional section-level info text (supports http/https links)
  if (info) {
    var infoDiv = document.createElement('div');
    infoDiv.className = 'section-info';
    var html = sectionInfoHTML(info);
    if (html !== info) {
      infoDiv.innerHTML = html;
    } else {
      infoDiv.textContent = info;
    }
    sec.appendChild(infoDiv);
  }
  return sec;
}

// ============================================================
// Pin validation (per column, summed for the gate)
// ============================================================
function validateAllPins() {
  var total = 0;
  eachCol(function() {
    var n = validatePinsInCol();
    total += n;
    var warn = genEl('pin-warning');
    if (warn) {
      warn.textContent = n ? n + (n === 1 ? ' pin needs' : ' pins need') + ' to be fixed!' : '';
      warn.classList.toggle('invisible', !n);
    }
  });
  gPinErrors = total;
  updateCloudBuildGate();
  return gPinErrors;
}

function validatePinsInCol() {
  // Gather all visible pin inputs
  var allPinInputs = Array.from(genAll('input[data-type="pin"]'));
  var visiblePins = allPinInputs.filter(function(el) {
    return isElementVisible(el);
  });

  // Clear ALL pin classes
  allPinInputs.forEach(function(el) {
      el.classList.remove('pin-error', 'pin-ok', 'pin-dup', 'pin-i2c', 'pin-en', 'pin-safe');
  });

  var bd = curBoard();
  var validPins = bd ? bd.valid_pins : null;
  var safePins = bd ? bd.safe_pins : null;

  // Map of value -> [{el, define}] for duplicate detection
  var pinValueMap = {};
  visiblePins.forEach(function(el) {
    var val = parseInt(el.value);
    if (isNaN(val)) return;
    if (!pinValueMap[val]) pinValueMap[val] = [];
    pinValueMap[val].push({
      el: el,
      define: (el.dataset.define || el.dataset.pin || '').toUpperCase()
    });
  });

  var pinErrors = 0;

  visiblePins.forEach(function(el) {
    var val = parseInt(el.value);
    var define = (el.dataset.define || el.dataset.pin || '').toUpperCase();

    // Blank — red: a visible pin box belongs to a chosen device and needs a value
    if (el.value.trim() === '') { el.classList.add('pin-error'); pinErrors++; return; }

    // NaN — red (invalid number)
    if (isNaN(val)) { el.classList.add('pin-error'); pinErrors++; return; }

    // 255 — no highlight (unused sentinel, stays dark)
    if (val === 255) return;

    // -1 — purple (EN pin)
    if (val === -1) { el.classList.add('pin-en'); return; }

    // Check valid_pins — red if not in list
    if (validPins && !validPins.includes(val)) {
      el.classList.add('pin-error');
      pinErrors++;
      return;
    }

    // Check duplicates
    var group = pinValueMap[val];
    if (group && group.length > 1) {
      var isI2c = (define.indexOf('SDA') >= 0 || define.indexOf('SCL') >= 0 || define.indexOf('I2C') >= 0);
      if (isI2c) {
        el.classList.add('pin-i2c'); // orange — allowed but warn
      } else {
        el.classList.add('pin-dup'); // yellow — compiles, but the hardware will not work
        pinErrors++;
      }
      return;
    }

    // All good — blue if safe, green if valid
    if (safePins && safePins.includes(val)) {
      el.classList.add('pin-safe'); // recommended safe pin
    } else {
      el.classList.add('pin-ok');   // valid but requires caution
    }
  });

  return pinErrors;
}

var gGateMsg = '';

// A cloud build costs a runner, so it stays off while a pin or a name would fail the compile.
// In multi mode the cloud build is hidden (single-environment only) and the file buttons gate on errors.
function updateCloudBuildGate() {
  var pinBad = gPinErrors > 0;
  var nameBad = gNameError;
  var multi = _multiMode || gCols.length > 1;
  var bad = pinBad || nameBad;
  var btn = genEl('cloud-build-btn');
  if (btn) {
    btn.disabled = bad || multi;
    btn.title = bad ? 'Fix the highlighted pins and names first' : '';
  }
  // The pin count sits in its own column; this note is the name side of the gate only
  var note = genEl('cloud-gate-note');
  if (note) {
    var msg = nameBad ? (gGateMsg || 'Fix the highlighted fields first!') : '';
    note.textContent = msg;
    note.classList.toggle('hidden', !msg);
  }
  // Pins gate the cloud build only; a name-level error blocks the files too
  var fileButtons = ['get-options-btn', 'get-pio-btn', 'copy-options-btn', 'copy-pio-btn',
                     'get-options-2', 'get-pio-2', 'copy-options-2', 'copy-pio-2'];
  fileButtons.forEach(function(id) {
    var b = genEl(id);
    if (b) b.disabled = nameBad;
  });
}

function isElementVisible(el) {
  var node = el;
  while (node && node !== document.body) {
    if (node.classList && node.classList.contains('hidden')) return false;
    node = node.parentNode;
  }
  return true;
}

// ============================================================
// Clear all sections — uncheck/deselect everything before reset
// ============================================================
function clearAllSections() {
  // SPI bus checkboxes
  genAll('input[type="checkbox"][data-spi-bus]').forEach(function(chk) {
    chk.checked = false;
    var bus = chk.dataset.spiBus;
    var pinsWrap = genEl('spi-pins-' + bus);
    if (pinsWrap) pinsWrap.classList.add('hidden');
    var nl = chk.nextElementSibling;
    if (nl && nl.tagName === 'SPAN') nl.style.color = '';
  });

  // Display dropdown — reset to first item
  var dspSel = genEl('dsp-sel');
  if (dspSel && parseInt(dspSel.value) !== 0) {
    dspSel.value = 0;
    onDisplayChange();
  }

  // Audio dropdown — reset to first item
  var audSel = genEl('aud-sel');
  if (audSel && parseInt(audSel.value) !== 0) {
    audSel.value = 0;
    onAudioChange();
  }

  // Item checkboxes only: optional and flag checkboxes live inside these sections too
  genAll('#input-section input[type="checkbox"][data-item-id]').forEach(function(chk) {
    chk.checked = false;
    var body = genEl(chk.dataset.itemId + '-body');
    if (body) body.classList.add('hidden');
    var nl = chk.nextElementSibling;
    if (nl && nl.tagName === 'SPAN') nl.style.color = '';
  });

  genAll('#peripherals-section input[type="checkbox"][data-item-id]').forEach(function(chk) {
    chk.checked = false;
    var body = genEl(chk.dataset.itemId + '-body');
    if (body) body.classList.add('hidden');
    var nl = chk.nextElementSibling;
    if (nl && nl.tagName === 'SPAN') nl.style.color = '';
  });

  // Optional sub-define checkboxes
  genAll('input[type="checkbox"][data-opt-for]').forEach(function(chk) {
    chk.checked = false;
    var ctrlCell = chk.closest('.ctrl-cell');
    if (!ctrlCell) return;
    var innerDiv = ctrlCell.querySelector('div[id]');
    var lbl = ctrlCell.querySelector('.opt-label');
    if (innerDiv) innerDiv.classList.add('hidden');
    if (lbl) lbl.classList.remove('checked');
    ctrlCell.querySelectorAll('input[type="checkbox"][data-type="flag"]').forEach(function(flagChk) {
      flagChk.checked = false;
    });
  });

  // Default item checkboxes
  genAll('input[type="checkbox"][data-def-item]').forEach(function(chk) {
    chk.checked = false;
    var defItem = chk.closest('.default-item');
    if (!defItem) return;
    var defCtrl = defItem.querySelector('.default-item-ctrl');
    if (defCtrl) defCtrl.classList.add('hidden');
    var defLbl = chk.nextElementSibling;
    if (defLbl) defLbl.style.color = '';
  });

  // Extra defines
  ['extra-defines-chk'].forEach(function(id) {
    var chk = genEl(id);
    if (chk) chk.checked = false;
    var ctrl = genEl(id.replace('-chk', '-ctrl'));
    if (ctrl) ctrl.classList.add('hidden');
    if (chk) {
      var nl = chk.nextElementSibling;
      if (nl && nl.tagName === 'SPAN') nl.style.color = '';
    }
  });
}

// ============================================================
// Reset pins button
// ============================================================
// quiet skips the preview update and alert, for applying a state from the URL.
function resetToBoardDefaults(quiet) {
  // Step 0: Clear all sections (uncheck/deselect everything)
  clearAllSections();
  // Step 1: Reset all pin inputs to their stored JSON defaults (or blank)
  genAll('input[data-type="pin"]').forEach(function(el) {
    el.value = (el.dataset.defaultVal !== undefined) ? el.dataset.defaultVal : '';
  });
  // Step 2: Apply board default_selects (enables sections, sets dropdowns/values)
  applyDefaultSelects();
  // Step 3: Apply board-specific default_pins (overrides matching pins)
  applyDefaultPins();
  validateAllPins();
  updateAllResetButtons();
  if (!quiet) {
    updatePreview(); // immediate update on reset (no debounce)
    showAlert('info', 'Reset to board defaults.', 2000);
  }
}

function resetPins() {
  resetToBoardDefaults(false);
}

// ============================================================
// Pin Configuration Preview (live, debounced 2 s)
// ============================================================
var _previewTimer = null;

function buildPreviewText() {
  var bd = curBoard();
  if (!bd) return '';
  var boardName = bd.name || 'Unknown Board';

  var dspSel = genEl('dsp-sel');
  var dspItems = gData.display.slice(1);
  var dspItem = dspSel ? dspItems[parseInt(dspSel.value)] : null;
  var dspName = dspItem ? dspItem.name : '';

  var audSel = genEl('aud-sel');
  var audItems = gData.audio.slice(1);
  var audItem = audSel ? audItems[parseInt(audSel.value)] : null;
  var audName = audItem ? audItem.name : '';

  var spiAssignments = collectSpiAssignments();
  var pinDiagram = buildPinDiagram();

  var out = boardName + '\n';
  out += 'Display: ' + dspName + '\n';
  out += 'Audio Decoder: ' + audName + '\n';
  spiAssignments.forEach(function(a) {
    out += 'SPI Bus ' + a.bus + ': ' + a.device + '\n';
  });
  out += '\n';
  pinDiagram.forEach(function(line) {
    out += line + '\n';
  });
  return out;
}

function updatePreview() {
  // The preview follows the mode, not the column count: one column in multi has its own
  if (_multiMode) {
    eachCol(function(col) {
      var pre = col.root.querySelector('.preview-text');
      if (pre) pre.textContent = buildPreviewText();
    });
  } else {
    var el = genEl('preview-text');
    if (el) el.textContent = gCols[0] ? withCol(gCols[0], buildPreviewText) : '';
  }
  validateNameFields();
  updateJsonDebug();   // same debounce as the pin preview
}

function schedulePreviewUpdate() {
  if (_previewTimer) clearTimeout(_previewTimer);
  _previewTimer = setTimeout(updatePreview, 2000);
}

// ============================================================
// Output generation: myoptions.h
// ============================================================
function optionsBanner() {
  var out = '';
  out += '/*        ************************************************************************      */\n';
  out += '/*        *        This file must be in the root folder of the sketch !!!        *      */\n';
  out += '/*        ************************************************************************      */\n';
  out += '/*        . . .  CHECK options.h for full options, examples, and overrides   . . .      */\n';
  out += '\n';
  return out;
}

function indentLines(text, pad) {
  return text.split('\n').map(function(line) { return line === '' ? '' : pad + line; }).join('\n');
}

function multiEnvDebugBlock() {
  var guards = gCols.map(function(col) {
    return withCol(col, function() { return firmwareEnvName().toUpperCase(); });
  });
  var first = guards[0] || 'MY_FIRMWARE';
  var lines = [];
  lines.push('// In VSCode, the first environment in platformio.ini is used to evaluate the #ifdef chains');
  lines.push('// The first "build_flags = -D' + first + '" is a #define... so to debug, we need to undefine it first:');
  lines.push('//');
  lines.push('//#undef ' + first);
  lines.push('//');
  lines.push('// Uncomment the next line for safety (pio does weird things otherwise)...');
  lines.push('//');
  lines.push('//#error YOU MUST COMMENT THE "#undef ' + first + '" AT THE TOP OF MYOPTIONS.H!');
  lines.push('//');
  lines.push('// Then uncomment the build to debug:');
  lines.push('//');
  guards.forEach(function(g) { lines.push('//#define ' + g); });
  return lines.join('\n') + '\n\n';
}

// One environment's body: summary, pin diagram and sections (no banner, no guard)
function optionsEnvBody(shareUrl) {
  var bd = curBoard();
  var out = '';
  if (!gCompact) {
    var boardName = bd ? bd.name : 'Unknown Board';
    var dspSel = genEl('dsp-sel');
    var dspItems = gData.display.slice(1);
    var dspItem = dspSel ? dspItems[parseInt(dspSel.value)] : null;
    var dspName = dspItem ? dspItem.name : '';
    var audSel = genEl('aud-sel');
    var audItems = gData.audio.slice(1);
    var audItem = audSel ? audItems[parseInt(audSel.value)] : null;
    var audName = audItem ? audItem.name : '';

    out += '// ' + boardName + '\n';
    out += '// Display: ' + dspName + '\n';
    out += '// Audio Decoder: ' + audName + '\n';
    collectSpiAssignments().forEach(function(a) {
      out += '// SPI Bus ' + a.bus + ': ' + a.device + '\n';
    });
    out += '//\n';
    buildPinDiagram().forEach(function(line) {
      out += '// ' + line + '\n';
    });
    out += '\n';
  }

  out += outputNameSection(shareUrl);
  out += outputSpiSection();
  out += outputSingleSelectSection(gData.display, 'display-section', 'dsp-sel', 'Display');
  out += outputSingleSelectSection(gData.audio, 'audio-section', 'aud-sel', 'Audio Decoder');
  out += outputCheckboxGroupSection(gData.input, 'input-section', 'Input');
  out += outputCheckboxGroupSection(gData.peripherals, 'peripherals-section', 'Peripherals');
  out += outputDefaultsSection();
  out += outputExtraDefinesSection();
  return out;
}

function generateOptionsH(shareUrl, envUrls) {
  // One environment writes today's unwrapped file even from an & link
  var multi = gCols.length > 1;
  var out = '#ifndef myoptions_h\n#define myoptions_h\n\n';

  if (!gCompact) {
    out += optionsBanner();
    if (updaterOn()) out += '#define ENABLE_OTA_UPDATES // enables online updates\n\n';
    if (multi) {
      out += '// This is a multi-environment myoptions.h created by the generator at ' + CANONICAL_URL + '\n';
      out += '// Here is the full URL for these builds: ' + shareUrl + '\n\n';
      out += multiEnvDebugBlock();
      gCols.forEach(function(col, i) {
        var guard = withCol(col, function() { return firmwareEnvName().toUpperCase(); });
        var url = (envUrls && envUrls[i]) ? envUrls[i] : shareUrl;
        if (i > 0) out += '\n';
        out += '#if defined(' + guard + ')\n\n';
        out += indentLines(withCol(col, function() { return optionsEnvBody(url); }), '  ')
          .replace(/\n+$/, '\n');
        out += '\n#endif // ' + guard + '\n';
      });
    } else if (gCols[0]) {
      out += withCol(gCols[0], function() { return optionsEnvBody(shareUrl); });
      // A hint for anyone reading the file on how to reach multi mode
      out += '\n// Activate multi-environment mode in the generator by inserting an ampersand (&) into the url after the hash.\n';
      out += '// For example: .../generator.html#~7Z... becomes .../generator.html#&~7Z...\n';
    }
  } else if (gCols[0]) {
    // The cloud-build request carries only what compiles: one environment, no banner or summary.
    out += withCol(gCols[0], function() { return optionsEnvBody(shareUrl); });
  }

  out += '\n#endif // myoptions_h\n';
  return out;
}

function sectionHeader(title) {
  // A request is compressed and nothing reads these titles, so they are only bytes there.
  if (gCompact) return '';
  return '\n/* --- ' + title + ' --- */\n';
}

function outputLine(define, value, comment, padWidth) {
  // In a request every column of padding costs three bytes once URL-encoded, so nothing is aligned.
  if (gCompact) return '#define ' + define + ' ' + String(value) + '\n';
  padWidth = padWidth || 21;
  var pad = Math.max(1, padWidth - define.length);
  var line = '#define ' + define;
  for (var j = 0; j < pad; j++) line += ' ';
  line += String(value);
  if (comment && !gCompact) {
    // Align /* to column 40 (1-indexed); minimum 1 space gap
    var commentPad = Math.max(1, 39 - line.length);
    for (var k = 0; k < commentPad; k++) line += ' ';
    line += '/* ' + commentText(comment) + ' */';
  }
  return line + '\n';
}

function outputFlagLine(define) {
  return '#define ' + define + '\n';
}

function outputNameSection(shareUrl) {
  if (gCompact) {
    // The configuration link is the first line of the issue, so the file carries only the name.
    return '#define FIRMWARE_NAME "' + firmwareNameValue() + '"\n';
  }
  if (extendedActive()) return outputExtendedFirmwareBlock('Firmware File', shareUrl);
  var def = firmwareFileFields()[0];
  var out = sectionHeader('Firmware File');
  out += outputLine(def.define, formatValue(firmwareNameValue(), def.type, def.define), def.comment);
  out += outputGeneratorUrlLine(shareUrl);
  return out;
}

// The device shows this link on its update page; the release pipeline reads it for releases.md
function outputGeneratorUrlLine(shareUrl) {
  return outputLine('GENERATOR_URL', formatValue(shareUrl, 'text', 'GENERATOR_URL'),
    'the link to this configuration in the generator');
}

// The release pipeline parses these lines: spacing and the // are not cosmetic
var OTA_COMMENT = '// filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer\'s Name / Github ID\n';

function outputExtendedFirmwareBlock(title, shareUrl) {
  var bd = curBoard() || {};
  var builder = builderNameValue();
  var boardEnv = (gActiveCol && gActiveCol.boardEnvName) || bd.env || '';
  var out = sectionHeader(title || 'Firmware File');
  out += '#define FIRMWARE "' + builder + '_' + firmwareEnvName() + '.bin" // "' +
         boardEnv + '", "' + boardMcu(bd) + '", "' + builder + '"\n';
  if (updaterOn()) out += OTA_COMMENT;
  out += '#define FIRMWARE_NAME "' + firmwareNameValue() + '"\n';
  out += '#define GENERATOR_URL "' + shareUrl + '"\n';
  return out;
}

function outputSpiSection() {
  var bd = curBoard();
  if (!bd) return '';
  var spiItems = gData.spi.slice(1);
  var hasAny = false;
  var body = '';
  spiItems.forEach(function(busObj) {
    var busKey = busObj.spi;
    if (!bd.spi || !bd.spi.includes(busKey)) return;
    // Only output pins for SPI buses that the user has checked
    var chk = genEl('spi-chk-' + busKey);
    if (!chk || !chk.checked) return;
    if (busObj.pins) {
      busObj.pins.forEach(function(pinName) {
        var el = genOne('input[data-pin="' + pinName + '"]');
        if (el && isElementVisible(el)) {
          body += outputLine(pinName, el.value, null);
          hasAny = true;
        }
      });
    }
  });
  if (!hasAny) return '';
  return sectionHeader(getSectionMeta(gData.spi).title || 'SPI BUS PINS') + body;
}

function outputSingleSelectSection(dataArr, secId, selId, defaultTitle) {
  var meta = getSectionMeta(dataArr);
  var items = meta.items;
  var sel = genEl(selId);
  if (!sel) return '';
  var item = items[parseInt(sel.value)];
  if (!item) return '';

  var out = sectionHeader(meta.title || defaultTitle);

  var isValueDefine = item.define && item.define.indexOf(' ') >= 0;
  var isBareFlag    = item.define && item.define.indexOf(' ') < 0;

  // 1. Item define if it carries a value (e.g. DSP_MODEL DSP_ILI9341)
  if (isValueDefine) {
    var vparts = item.define.split(' ');
    out += outputLine(vparts[0], vparts.slice(1).join(' '), null);
  }

  // 2. Pins
  var pins = item.pins;
  if (pins) {
    if (typeof pins === 'string') pins = [pins];
    pins.forEach(function(pinName) {
      var el = genOne('#' + secId + '-detail input[data-pin="' + pinName + '"]');
      if (!el) el = genOne('#' + secId + '-detail [data-define="' + pinName + '"]');
      if (el && isElementVisible(el)) {
        out += outputLine(pinName, el.value, null);
      }
    });
  }

  // 3. Optional defines (enabled by checkbox) + always-output bare flags with optional:false
  if (item.defines) {
    item.defines.forEach(function(def) {
      // Always-output embedded bare flags (e.g. DTYPE INITR_BLACKTAB with optional:false)
      if (def.type === 'flag' && def.optional === false) {
        var fp = def.define.split(' ');
        if (fp.length >= 2) {
          out += outputLine(fp[0], fp.slice(1).join(' '), null);
        } else {
          out += outputFlagLine(def.define);
        }
        return;
      }
      // Skip mandatory (handled in step 5)
      if (def.optional === false) return;

      var ctrl = findControlInContainer(def.define, secId + '-detail');
      if (!ctrl) return;
      var optChk = findOptCheckbox(def.define, secId + '-detail');
      if (optChk && !optChk.checked) return;
      if (!isElementVisible(ctrl)) return;

      // Optional flag: just output bare define when checkbox is enabled
      if (def.type === 'flag') {
        var ofp = def.define.split(' ');
        if (ofp.length >= 2) out += outputLine(ofp[0], ofp.slice(1).join(' '), null);
        else out += outputFlagLine(def.define);
        return;
      }

      var val = getControlValue(ctrl, def.type);
      out += outputLine(def.define, formatValue(val, def.type, def.define), def.comment || null);
    });
  }

  // 4. Bare-flag item.define (e.g. USE_ES8311) - after pins and optional defines
  if (isBareFlag) {
    out += outputFlagLine(item.define);
  }

  // 5. Mandatory defines (optional === false, non-flag)
  if (item.defines) {
    item.defines.forEach(function(def) {
      if (def.optional !== false) return; // skip optional
      if (def.type === 'flag') return;   // already handled in step 3

      var ctrl = findControlInContainer(def.define, secId + '-detail');
      if (!ctrl || !isElementVisible(ctrl)) return;

      var val = getControlValue(ctrl, def.type);
      out += outputLine(def.define, formatValue(val, def.type, def.define), def.comment || null);
    });
  }

  return out;
}

function outputCheckboxGroupSection(dataArr, secId, defaultTitle) {
  var meta = getSectionMeta(dataArr);
  var items = meta.items;
  var out = '';
  var body = '';

  items.forEach(function(item, idx) {
    var itemId = secId + '-item-' + idx;
    var chk = genEl(itemId + '-chk');
    if (!chk || !chk.checked) return;

    // Top-level define
    if (item.define) {
      var parts = item.define.split(' ');
      if (parts.length >= 2) {
        body += outputLine(parts[0], parts.slice(1).join(' '), null);
      } else {
        body += outputFlagLine(item.define);
      }
    }

    // Pins
    var pins = item.pins;
    if (pins) {
      if (typeof pins === 'string') pins = [pins];
      pins.forEach(function(pinName) {
        var el = genOne('#' + itemId + '-body input[data-pin="' + pinName + '"]');
        if (el && isElementVisible(el)) {
          body += outputLine(pinName, el.value, null);
        }
      });
    }

    // Defines
    if (item.defines) {
      item.defines.forEach(function(def) {
        if (def.type === 'flag' && def.optional === false) {
          var flagParts = def.define.split(' ');
          if (flagParts.length >= 2) {
            body += outputLine(flagParts[0], flagParts.slice(1).join(' '), null);
          } else {
            body += outputFlagLine(def.define);
          }
          return;
        }

        var ctrl = findControlInContainer(def.define, itemId + '-body');
        if (!ctrl || !isElementVisible(ctrl)) return;

        var optChk = findOptCheckbox(def.define, itemId + '-body');
        if (optChk && !optChk.checked) return;

        var val = getControlValue(ctrl, def.type);
        var formatted = formatValue(val, def.type, def.define);

        if (def.type === 'flag') {
          var fp = def.define.split(' ');
          if (fp.length >= 2) {
            body += outputLine(fp[0], fp.slice(1).join(' '), def.comment || null);
          } else {
            body += outputFlagLine(def.define);
          }
        } else {
          body += outputLine(def.define, formatted, def.comment || null);
        }
      });
    }
  });

  if (!body) return '';
  return sectionHeader(meta.title || defaultTitle) + body;
}

function outputDefaultsSection() {
  var meta = getSectionMeta(gData.defaults);
  var items = meta.items;
  var body = '';

  items.forEach(function(item) {
    // Locale select — output DSP_LANGUAGE
    if (item.type === 'locale_select') {
      var locChk = genEl('locale-chk');
      if (!locChk || !locChk.checked) return;
      var locSel = genEl('locale-sel');
      if (locSel) body += outputLine(item.define, '"' + locSel.value + '"');
      return;
    }
    // Timezone select — output TIMEZONE_NAME and TIMEZONE_POSIX
    if (item.type === 'timezone_select') {
      var tzChk = genEl('tz-chk');
      if (!tzChk || !tzChk.checked) return;
      var tzSel = genEl('tz-sel');
      if (!tzSel) return;
      var tzName = tzSel.value;
      var tzPosix = gData.timezones[tzName] || '';
      body += outputLine(item.define + '_NAME', '"' + tzName + '"', null);
      body += outputLine(item.define + '_POSIX', '"' + tzPosix + '"', null);
      return;
    }

    var chk = genOne('[data-def-item="' + item.define + '"]');
    if (!chk || !chk.checked) return;

    // flag type: bare define, no value widget
    if (item.type === 'flag') {
      body += item.comment ? outputLine(item.define, '', item.comment) : outputFlagLine(item.define);
      return;
    }

    var ctrlDiv = chk.closest('.default-item').querySelector('.default-item-ctrl');
    if (!ctrlDiv) return;
    var ctrl = findControlInContainer(item.define, null, ctrlDiv);
    if (!ctrl) return;

    var val = getControlValue(ctrl, item.type);
    var formatted = formatValue(val, item.type, item.define);
    body += outputLine(item.define, formatted, item.comment || null);
  });

  if (!body) return '';
  return sectionHeader(meta.title || 'User Defaults') + body;
}

function outputExtraDefinesSection() {
  var chk = genEl('extra-defines-chk');
  var txt = genEl('extra-defines-text');
  if (!chk || !chk.checked || !txt) return '';

  var raw = txt.value || '';
  if (!raw.trim()) return '';

  var normalized = raw.replace(/\r\n?/g, '\n');
  var out = sectionHeader('Extra defines');
  out += normalized;
  if (!normalized.endsWith('\n')) out += '\n';
  return out;
}

// ============================================================
// Control value helpers
// ============================================================
function findControlInContainer(defineName, containerId, containerEl) {
  var container = containerEl || (containerId ? genEl(containerId) : colRoot());
  if (!container) container = colRoot();

  // Radio groups: find checked radio
  var radios = container.querySelectorAll('input[type="radio"][data-define="' + defineName + '"]');
  if (radios.length > 0) {
    for (var i = 0; i < radios.length; i++) {
      if (radios[i].checked) return radios[i];
    }
    return radios[0];
  }

  var el = container.querySelector('[data-define="' + defineName + '"]');
  return el;
}

function findVisibleControl(defineName, containerId) {
  var container = containerId ? genEl(containerId) : colRoot();
  if (!container) container = colRoot();
  var els = container.querySelectorAll('[data-define="' + defineName + '"]');
  for (var i = 0; i < els.length; i++) {
    if (isElementVisible(els[i])) return els[i];
  }
  return null;
}

function findOptCheckbox(defineName, containerId) {
  var container = containerId ? genEl(containerId) : colRoot();
  if (!container) return null;
  return container.querySelector('input[type="checkbox"][data-opt-for="' + defineName + '"]');
}

function getControlValue(ctrl, type) {
  if (!ctrl) return '';
  if (ctrl.tagName === 'INPUT') {
    if (ctrl.type === 'checkbox') return ctrl.checked;
    return ctrl.value;
  }
  if (ctrl.tagName === 'SELECT') return ctrl.value;
  return ctrl.value || ctrl.textContent || '';
}

function formatValue(val, type, defineName) {
  if (type === 'text') return '"' + val + '"';
  if (type === 'char' || type === 'spi') return "'" + val + "'";
  // boolean, numeric, enum, pin: raw value
  return String(val);
}

// Trimmed text of a visible control, for values that compose other output
function textControlValue(defineName) {
  var ctrl = findVisibleControl(defineName, null);
  return ctrl ? String(ctrl.value).trim() : '';
}

function builderNameValue() {
  var el = document.getElementById('builder-name');
  return el ? String(el.value).trim() : '';
}

function updaterChecked() {
  var el = document.getElementById('enable-updater');
  return !!(el && el.checked);
}

// Blank FIRMWARE_NAME is allowed; every output uses the same default name
function firmwareNameValue() {
  return textControlValue('FIRMWARE_NAME') || FIRMWARE_NAME_DEFAULT;
}

function isFirmwareFileField(defineName) {
  return defineName === 'FIRMWARE_NAME';
}

// Set a define's control without the visibility rule, for restoring a link
function setDefineValue(defineName, val) {
  genAll('[data-define="' + defineName + '"]').forEach(function(el) {
    if (el.tagName === 'SELECT') el.value = val;
    else if (el.type === 'radio') el.checked = (el.value === String(val));
    else if (el.type !== 'checkbox') el.value = val;
  });
}

// The [env:...] name, derived from FIRMWARE_NAME exactly as platformio.ini is
function firmwareEnvName() {
  var name = firmwareNameValue();
  return name.toLowerCase().replace(/[^a-z0-9_]/g, '_').replace(/^_+|_+$/g, '') || 'my_firmware';
}

// Normalised environment name shared by the duplicate check and the writers
function envNameKey(name) {
  return String(name || FIRMWARE_NAME_DEFAULT).toLowerCase()
    .replace(/[^a-z0-9_]/g, '_').replace(/^_+|_+$/g, '') || 'my_firmware';
}

function envNameDuplicated(col) {
  var key = withCol(col, function() { return envNameKey(firmwareNameValue()); });
  var n = 0;
  eachCol(function() { if (envNameKey(firmwareNameValue()) === key) n++; });
  return n > 1;
}

// FIRMWARE_NAME needs 7 characters; blank uses "my firmware" and is a grey hint.
// The builder becomes a folder and asset prefix; Enable Updater needs it.
function validateNameFields() {
  var errors = false;
  var gate = '';
  var dup = false;
  var keys = {};
  eachCol(function() {
    var k = envNameKey(firmwareNameValue());
    if (keys[k]) dup = true;
    keys[k] = true;
  });

  eachCol(function() {
    var el = genEl('name-warning');
    if (!el) return;
    var msgs = [];
    var name = textControlValue('FIRMWARE_NAME');
    var nameShort = name.length > 0 && name.length < 7;
    if (nameShort) msgs.push('Firmware Name must be 7 characters or more.');
    if (dup && envNameDuplicated(curCol())) msgs.push('Another environment already uses this name.');
    var muted = false;
    if (!msgs.length && name === '') {
      msgs.push('Must be 7 characters or more.  Leave blank for "' + FIRMWARE_NAME_DEFAULT + '".');
      muted = true;
    }
    el.textContent = msgs.join(' ');
    el.classList.toggle('muted', muted);
    el.classList.toggle('hidden', msgs.length === 0);
    if (nameShort) { errors = true; if (!gate) gate = 'Firmware Name needs 7 characters or more!'; }
    if (dup && envNameDuplicated(curCol())) { errors = true; if (!gate) gate = 'Two environments share a name!'; }
  });

  var bw = document.getElementById('builder-warning');
  if (bw) {
    var bmsgs = [];
    var b = builderNameValue();
    if (b && !/^[A-Za-z0-9][A-Za-z0-9._-]*$/.test(b)) {
      bmsgs.push('Builder Name must be a folder name: letters, digits, dot, dash or underscore, no spaces.');
    }
    if (updaterChecked() && b === '') {
      bmsgs.push('Enable Updater needs a Builder Name first.');
    }
    if (b !== '' || updaterChecked()) {
      eachCol(function() {
        if (curBoard() && !boardMcu(curBoard())) {
          var msg = 'This board has no board_build.mcu, so the FIRMWARE chip field cannot be written.';
          if (bmsgs.indexOf(msg) < 0) bmsgs.push(msg);
        }
      });
    }
    bw.textContent = bmsgs.join(' ');
    bw.classList.toggle('hidden', bmsgs.length === 0);
    if (bmsgs.length) { errors = true; if (!gate) gate = bmsgs[0]; }
  }

  gNameError = errors;
  gGateMsg = gate;
  updateCloudBuildGate();
  return !errors;
}

// A Builder Name writes the release FIRMWARE line in every environment
function extendedActive() {
  return builderNameValue() !== '';
}

// Enable Updater adds ENABLE_OTA_UPDATES and the OTA comment; it needs a builder
function updaterOn() {
  return updaterChecked() && builderNameValue() !== '';
}

function stateBuilder(state) {
  if (!state) return '';
  if (typeof state.by === 'string') return state.by.trim();
  var v = state.v || {};   // links written before by existed
  return (typeof v.BUILDER_NAME === 'string') ? v.BUILDER_NAME.trim() : '';
}

function stateUpdater(state) {
  if (!state) return false;
  if (state.eu === true) return true;
  if (state.eu === false) return false;
  return stateBuilder(state) !== '';   // legacy links: a builder implied ENABLE_OTA_UPDATES
}

// ============================================================
// SPI assignments for summary comment
// ============================================================
function collectSpiAssignments() {
  var assignments = [];

  // Display - SPI type always uses Bus A
  var dspSel = genEl('dsp-sel');
  var dspItems = gData.display.slice(1);
  if (dspSel) {
    var dspItem = dspItems[parseInt(dspSel.value)];
    if (dspItem && dspItem.type === 'SPI') {
      assignments.push({ bus: 'A', device: dspItem.name });
    }
  }

  // Check all spi-type selectors in visible sections
  var spiSels = genAll('select[data-type="spi"]');
  spiSels.forEach(function(sel) {
    if (!isElementVisible(sel)) return;
    var bus = sel.value;
    var scope = sel.dataset.scope || '';
    // Find device name from scope
    var deviceName = getDeviceNameForScope(scope);
    if (deviceName) {
      assignments.push({ bus: bus, device: deviceName });
    }
  });

  return assignments;
}

function getDeviceNameForScope(scope) {
  if (!scope) return null;

  // Check input items
  var inputItems = gData.input.slice(1);
  for (var i = 0; i < inputItems.length; i++) {
    var itemId = 'input-section-item-' + i;
    if (scope.startsWith(itemId)) return inputItems[i].name;
  }

  // Check peripherals items
  var periphItems = gData.peripherals.slice(1);
  for (var j = 0; j < periphItems.length; j++) {
    var pId = 'peripherals-section-item-' + j;
    if (scope.startsWith(pId)) return periphItems[j].name;
  }

  // Audio
  if (scope === 'audio') {
    var audSel = genEl('aud-sel');
    var audItems = gData.audio.slice(1);
    if (audSel) return audItems[parseInt(audSel.value)].name;
  }

  return null;
}

// ============================================================
// ASCII Pin Diagram + Pins Inventory
// ============================================================
function buildPinDiagram() {
  var bd = curBoard();
  var lines = [];

  // Only match pure integers (avoids "3V3" parsing as 3, "5V" as 5, etc.)
  function parsePin(s) {
    var str = String(s).trim();
    if (!/^-?\d+$/.test(str)) return NaN;
    return parseInt(str, 10);
  }

  // Build pin -> [define names] map for all visible pin inputs
  // A pin can serve multiple functions (e.g. SPI MISO shared by display + SD card)
  var pinDefMap = {};
  var allPinInputs = genAll('input[data-type="pin"]');
  allPinInputs.forEach(function(el) {
    if (!isElementVisible(el)) return;
    var val = parsePin(el.value);
    if (isNaN(val) || val === 255) return; // 255 = unused sentinel, exclude from diagram
    var defName = el.dataset.define || el.dataset.pin;
    if (!defName) return;
    if (pinDefMap[val] === undefined) pinDefMap[val] = [];
    if (pinDefMap[val].indexOf(defName) === -1) pinDefMap[val].push(defName);
  });

  // Helper: get joined label for a pin number (e.g. "TFT_RST + VS1053_RST")
  function pinLabel(n) {
    return (pinDefMap[n] !== undefined) ? pinDefMap[n].join(' + ') : '';
  }

  var hasAscii = bd && bd.right_pins && bd.left_pins;

  // Track which pin numbers appear in the ASCII diagram
  var diagramPins = {};

  if (hasAscii) {
    // In the JSON: left_pins = left column of diagram, right_pins = right column
    var diagLeft  = bd.left_pins;
    var diagRight = bd.right_pins;

    diagLeft.forEach(function(p) { var n = parsePin(p); if (!isNaN(n)) diagramPins[n] = true; });
    diagRight.forEach(function(p) { var n = parsePin(p); if (!isNaN(n)) diagramPins[n] = true; });

    var rows = Math.max(diagLeft.length, diagRight.length);

    // Compute max left cell width
    var maxLeftLen = 0;
    for (var i = 0; i < rows; i++) {
      var lp = String(i < diagLeft.length ? diagLeft[i] : '');
      var lpDef = pinLabel(parsePin(lp));
      var lCell = (lpDef ? lpDef + ' ' : '') + lp;
      if (lCell.length > maxLeftLen) maxLeftLen = lCell.length;
    }

    var leftW = maxLeftLen;
    lines.push(padLeft('', leftW) + ' |----------|');

    for (var r = 0; r < rows; r++) {
      var lp2 = String(r < diagLeft.length ? diagLeft[r] : '');
      var rp  = String(r < diagRight.length ? diagRight[r] : '');
      var lpDef2 = pinLabel(parsePin(lp2));
      var rpDef  = pinLabel(parsePin(rp));
      var leftCell  = (lpDef2 ? lpDef2 + ' ' : '') + lp2;
      var rightCell = rp + (rpDef ? ' ' + rpDef : '');
      lines.push(padLeft(leftCell, leftW) + ' |          | ' + rightCell);
    }

    lines.push(padLeft('', leftW) + ' |----------|');
  }

  // Build pins inventory: pins not shown in ASCII diagram (or all pins if no diagram)
  var inventoryPins = [];
  Object.keys(pinDefMap).forEach(function(pinStr) {
    var n = parseInt(pinStr, 10);
    if (hasAscii && diagramPins[n]) return; // already shown in diagram
    inventoryPins.push({ num: n, name: pinDefMap[n].join(' + ') });
  });
  // Sort numerically (-1 first, then ascending)
  inventoryPins.sort(function(a, b) { return a.num - b.num; });

  if (inventoryPins.length > 0) {
    if (lines.length > 0) lines.push(''); // blank separator after ASCII diagram
    lines.push(' Pin  Function');
    lines.push(' ---  --------');
    inventoryPins.forEach(function(p) {
      var pinStr = String(p.num);
      // Pin starts at column 5, Function at column 10 (1-indexed from start of full line)
      // Since '// ' (3 chars) is prepended, we add 1 leading space then pad pin to 5 chars
      var padded = pinStr;
      while (padded.length < 5) padded += ' ';
      lines.push(' ' + padded + p.name);
    });
  }

  return lines;
}

function padLeft(str, width) {
  while (str.length < width) str = ' ' + str;
  return str;
}

// ============================================================
// platformio.ini generation
// ============================================================
// Board sections are compared on the settings they emit, not the board name
function boardSectionSignature(bd) {
  if (!bd) return '';
  var skip = ['name', 'default_pins', 'default_selects', 'spi', 'valid_pins', 'safe_pins',
              'left_pins', 'right_pins', 'image', 'info', 'url', 'urls'];
  var keys = Object.keys(bd).filter(function(k) { return skip.indexOf(k) < 0; }).sort();
  return keys.map(function(k) { return k + '=' + String(bd[k]); }).join('\n');
}

// Each column gets the board env section it uses: identical settings share one,
// a collision between differing settings gets _1, _2...
function assignBoardEnvNames() {
  var used = {};
  var byBase = {};
  gCols.forEach(function(col) {
    var bd = col.boardData || {};
    var base = bd.env || 'board';
    var sig = boardSectionSignature(bd);
    if (!byBase[base]) byBase[base] = [];
    var chosen = '';
    if (!used[base]) {
      used[base] = sig;
      byBase[base].push(base);
      chosen = base;
    } else if (used[base] === sig) {
      chosen = base;
    } else {
      var existing = byBase[base].filter(function(n) { return used[n] === sig; })[0];
      if (existing) {
        chosen = existing;
      } else {
        var n = 1;
        while (used[base + '_' + n]) n++;
        chosen = base + '_' + n;
        used[chosen] = sig;
        byBase[base].push(chosen);
      }
    }
    col.boardEnvName = chosen;
  });
}

function boardEnvFor(col) {
  return (col && col.boardEnvName) || (col && col.boardData && col.boardData.env) || 'board';
}

function pioEnvBanner() {
  return '\n; -----------------------------------------------------------------------\n' +
         '; RADIO FIRMWARES\n' +
         '; -----------------------------------------------------------------------\n';
}

function generatePlatformioIni() {
  if (!gCols.length) return '; No board selected\n';
  var multi = gCols.length > 1;
  assignBoardEnvNames();
  var builder = builderNameValue();
  var headerName = withCol(gCols[0], firmwareNameValue);
  var header = buildPioHeader(headerName, multi, builder);

  if (!multi) {
    return withCol(gCols[0], function() {
      var bd = curBoard();
      if (!bd) return '; No board selected\n';
      return header + buildBoardSection_pio(bd) +
        buildEnvSection_pio(bd, firmwareEnvName(), firmwareNameValue(), true);
    });
  }

  var out = header;
  var seenBoards = {};
  gCols.forEach(function(col) {
    if (!col.boardData) return;
    var envName = boardEnvFor(col);
    if (seenBoards[envName]) return;
    seenBoards[envName] = true;
    out += buildBoardSection_pio(col.boardData, envName);
  });
  out += pioEnvBanner();
  var firstEnv = true;
  gCols.forEach(function(col) {
    if (!col.boardData) return;
    var envOut = withCol(col, function() {
      return buildEnvSection_pio(curBoard(), firmwareEnvName(), firmwareNameValue(), false,
        boardEnvFor(col));
    });
    out += (firstEnv ? '' : '\n') + envOut;
    firstEnv = false;
  });
  return out;
}

function buildPioHeader(firmwareName, multi, builder) {
  // The link lives in myoptions.h now; [url] stays in the template for cloud_build.py
  var text = gPioIni.replace(/^; \[url\]\r?\n/m, '');
  if (multi && builder) {
    text = text.replace(/^; \[radio_name\] \(generated by [^\r\n]*\)\r?\n/m,
      '; ' + builder + "'s Radios\n");
    if (text.indexOf('[radio_name]') >= 0) text = text.replace('[radio_name]', builder + "'s Radios");
    return text;
  }
  return text.replace('[radio_name]', firmwareName);
}

function buildBoardSection_pio(bd, envName) {
  var out = '\n';
  out += '; -----------------------------------------------------------------------\n';
  out += '; Board: ' + bd.name + '\n';
  out += '; -----------------------------------------------------------------------\n';
  out += '[' + (envName || bd.env) + ']\n';
  out += 'extends = ehradio\n';
  out += 'board = ' + bd.board + '\n';

  // board_build.*, board_upload.*, and any other generic platformio.ini fields
  var skipFields = ['name', 'env', 'board', 'build_flags', 'default_pins', 'default_selects', 'spi', 'valid_pins', 'safe_pins', 'left_pins', 'right_pins', 'image', 'info', 'url', 'urls'];
  Object.keys(bd).forEach(function(key) {
    if (skipFields.includes(key)) return;
    out += key + ' = ' + bd[key] + '\n';
  });

  // build_flags
  if (bd.build_flags) {
    out += 'build_flags =\n';
    out += '  ${ehradio.build_flags}\n';
    out += '  ' + bd.build_flags + '\n';
  }

  return out;
}

function buildEnvSection_pio(bd, envName, firmwareName, withBanner, boardEnv) {
  boardEnv = boardEnv || bd.env || 'board';
  var out = withBanner ? pioEnvBanner() : '';
  out += '[env:' + envName + ']\n';
  out += 'extends = ' + boardEnv + '\n';
  out += 'build_flags =\n';
  out += '  ${' + boardEnv + '.build_flags}\n';
  out += '  -D' + envName.toUpperCase() + '\n';

  // Collect lib_deps from all active items
  var libDepsStr = '';
  var buildFilterStr = '';

  function addLibDep(val) {
    if (!val || val === '') return;
    // Handle JSON arrays (multiple library references)
    if (Array.isArray(val)) {
      val.forEach(function(v) { addLibDep(v); });
      return;
    }
    // Keep ${library.xxx} references unresolved - the [library] section is in the header
    var trimmed = val.trim();
    if (!trimmed) return;
    if (!libDepsStr.includes(trimmed)) {
      libDepsStr += (libDepsStr ? '\n  ' : '') + trimmed;
    }
  }

  function addBuildFilter(val) {
    if (!val || val === '') return;
    // Handle JSON arrays (multiple source filter patterns)
    if (Array.isArray(val)) {
      val.forEach(function(v) { addBuildFilter(v); });
      return;
    }
    var trimmed = val.trim();
    if (!trimmed) return;
    if (!buildFilterStr.includes(trimmed)) {
      buildFilterStr += (buildFilterStr ? '\n  ' : '') + trimmed;
    }
  }

  // Display
  var dspSel = genEl('dsp-sel');
  var dspItems = gData.display.slice(1);
  if (dspSel) {
    var dspItem = dspItems[parseInt(dspSel.value)];
    if (dspItem) {
      addLibDep(dspItem.lib_deps);
      addBuildFilter(dspItem.build_src_filter);
    }
  }

  // Audio
  var audSel = genEl('aud-sel');
  var audItems = gData.audio.slice(1);
  if (audSel) {
    var audItem = audItems[parseInt(audSel.value)];
    if (audItem) {
      addLibDep(audItem.lib_deps);
      addBuildFilter(audItem.build_src_filter);
    }
  }

  // Input items
  gData.input.slice(1).forEach(function(item, idx) {
    var chk = genEl('input-section-item-' + idx + '-chk');
    if (!chk || !chk.checked) return;
    addLibDep(item.lib_deps);
    addBuildFilter(item.build_src_filter);
  });

  // Peripherals items
  gData.peripherals.slice(1).forEach(function(item, idx) {
    var chk = genEl('peripherals-section-item-' + idx + '-chk');
    if (!chk || !chk.checked) return;
    addLibDep(item.lib_deps);
    addBuildFilter(item.build_src_filter);
  });

  // lib_deps
  out += 'lib_deps =\n';
  out += '  ${ehradio.lib_deps}\n';
  if (libDepsStr) {
    libDepsStr.split('\n').forEach(function(l) {
      if (l.trim()) out += '  ' + l.trim() + '\n';
    });
  }

  // build_src_filter
  out += 'build_src_filter =\n';
  out += '  ${ehradio.build_src_filter}\n';
  if (buildFilterStr) {
    buildFilterStr.split('\n').forEach(function(l) {
      if (l.trim()) out += '  ' + l.trim() + '\n';
    });
  }

  return out;
}

function resolveLibraryRef(val) {
  if (!val) return '';
  // Match ${library.xxx}
  return val.replace(/\$\{library\.([^}]+)\}/g, function(match, libKey) {
    // Extract from gPioIni [library] section
    var lines = gPioIni.split('\n');
    var inLib = false;
    for (var i = 0; i < lines.length; i++) {
      if (lines[i].trim() === '[library]') { inLib = true; continue; }
      if (inLib && lines[i].startsWith('[')) { inLib = false; }
      if (inLib) {
        var eqIdx = lines[i].indexOf('=');
        if (eqIdx > 0) {
          var key = lines[i].substring(0, eqIdx).trim();
          var libVal = lines[i].substring(eqIdx + 1).trim();
          // Strip comments
          var semiIdx = libVal.indexOf(';');
          if (semiIdx > 0) libVal = libVal.substring(0, semiIdx).trim();
          if (key === libKey) {
            // Handle aliases like ${library.st7735}
            return resolveLibraryRef(libVal);
          }
        }
      }
    }
    return match; // unresolved
  });
}

// ============================================================
// File download / copy helpers
// ============================================================
// One single-environment URL per column, for each block's GENERATOR_URL
function envShareUrls() {
  var by = builderNameValue();
  var eu = updaterChecked();
  return Promise.all(gCols.map(function(col) {
    return withCol(col, function() {
      var st = { sv: 3 };
      var env = serializeEnvState();
      Object.keys(env).forEach(function(k) { st[k] = env[k]; });
      if (by) { st.by = by; st.eu = eu; }
      return encodeStateFragment(JSON.stringify(st)).then(function(hash) {
        return CANONICAL_URL + '#' + hash;
      });
    });
  }));
}

function getFile(type) {
  shareUrls().then(function(urls) {
    if (type === 'options') {
      envShareUrls().then(function(envUrls) {
        downloadFile('myoptions.h', generateOptionsH(urls.canonical, envUrls));
        window.location.href = urls.local;
      });
    } else {
      downloadFile('platformio.ini', generatePlatformioIni());
      window.location.href = urls.local;
    }
  });
}

function copyFile(type) {
  shareUrls().then(function(urls) {
    if (type === 'options') {
      envShareUrls().then(function(envUrls) {
        var content = generateOptionsH(urls.canonical, envUrls);
        copyTextThen(content, 'myoptions.h copied to clipboard!', urls.local);
      });
    } else {
      copyTextThen(generatePlatformioIni(), 'platformio.ini copied to clipboard!', urls.local);
    }
  });
}

function copyTextThen(content, okMsg, localUrl) {
  if (!navigator.clipboard) {
    window.location.href = localUrl;
    window.prompt('Clipboard unavailable - copy this:', content);
    return;
  }
  navigator.clipboard.writeText(content).then(function() {
    window.location.href = localUrl;
    showAlert('info', okMsg, 2500);
  }, function() {
    window.location.href = localUrl;
    showAlert('error', 'Could not copy to clipboard.', 3000);
  });
}

// Opens the issue the cloud build workflow watches. GitHub refuses .h and .ini uploads, so the two
// files travel as text between the marks the template carries. A body in the URL replaces the
// template, so the page assembles the body itself: template text with the marks filled in.
var CLOUD_BUILD_ISSUE_URL = 'https://github.com/trip5/ehRadio/issues/new';
var CLOUD_BUILD_TEMPLATE_URL =
  'https://raw.githubusercontent.com/trip5/ehRadio/main/.github/ISSUE_TEMPLATE/cloud-build.md';
var CLOUD_BUILD_MAX_URL = 7500;   // GitHub refuses a request URL over 8192 characters

function cloudBuildIssueUrl(body) {
  var name = gCols[0] ? withCol(gCols[0], firmwareNameValue) : FIRMWARE_NAME_DEFAULT;
  var url = CLOUD_BUILD_ISSUE_URL
    + '?template=cloud-build.md'
    + '&title=' + encodeURIComponent('Firmware request: ' + name);
  if (body) url += '&body=' + encodeURIComponent(body);
  return url;
}

function openCloudBuildIssue(win, url, clipboard) {
  if (clipboard && navigator.clipboard) {
    navigator.clipboard.writeText(clipboard).catch(function () { /* the page still works */ });
    showAlert('info', 'The request is on your clipboard - paste it into the body before submitting.', 8000);
  }
  if (win) {
    try { win.location = url; } catch (e) { window.open(url, '_blank'); }
  } else {
    window.open(url, '_blank');
  }
}

// The request is text, and the two defines the release pipeline needs stay out of it.
function generateOptionsHCompact() {
  var saved = gCompact;
  gCompact = true;
  try { return generateOptionsH(); } finally { gCompact = saved; }
}

// Banner comments exist to be read; in a request they are only length, so whole-line ';' comments
// go and blank lines with them.
function stripIniNoise(text) {
  return text.split('\n').filter(function (line) {
    var trimmed = line.trim();
    return trimmed !== '' && trimmed.charAt(0) !== ';';
  }).join('\n') + '\n';
}

function generatePlatformioIniCompact() {
  if (!gCols[0]) return '';
  return withCol(gCols[0], function() {
    var bd = curBoard();
    if (!bd) return '';
    return stripIniNoise(buildBoardSection_pio(bd) +
      buildEnvSection_pio(bd, firmwareEnvName(), firmwareNameValue(), true));
  });
}

function replaceBlock(text, start, end, inner) {
  var from = text.indexOf(start);
  var to = text.indexOf(end);
  if (from < 0 || to < from) return text + '\n\n' + start + '\n\n' + inner + '\n\n' + end + '\n';
  return text.slice(0, from + start.length) + '\n\n' + inner + '\n\n' + text.slice(to);
}

// The link is the first line of the request; the workflow parses the blocks and never the link.
function assembleRequest(template, parts, shareUrl) {
  var body = template.replace(/^---[\s\S]*?---\s*/, '');
  body = body.replace(/^Firmware:.*$/m, function () { return 'Firmware: ' + shareUrl; });
  body = replaceBlock(body, 'MYOPTIONS_H_START/', '/MYOPTIONS_H_END', parts.header);
  return replaceBlock(body, 'PLATFORMIO_INI_START/', '/PLATFORMIO_INI_END', parts.ini);
}

// deflate-raw into base64url: one line of A-Za-z0-9-_ that no source file can be mistaken for, and
// the validator tells the two apart by that alone.
function compressBlock(text) {
  if (typeof CompressionStream === 'undefined') return Promise.reject(new Error('no CompressionStream'));
  var stream = new Blob([text]).stream().pipeThrough(new CompressionStream('deflate-raw'));
  return new Response(stream).arrayBuffer().then(function (buffer) {
    var bytes = new Uint8Array(buffer), binary = '';
    for (var i = 0; i < bytes.length; i++) binary += String.fromCharCode(bytes[i]);
    return btoa(binary).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
  });
}

// Compressed where the browser can, plain text where it cannot - the URL guard decides if that fits.
function cloudBuildBlocks() {
  var header = generateOptionsHCompact(), ini = generatePlatformioIniCompact();
  return Promise.all([compressBlock(header), compressBlock(ini)]).then(function (parts) {
    return { header: parts[0], ini: parts[1] };
  }, function () {
    return { header: header, ini: ini };
  });
}

// Used only when the template cannot be fetched: the marks, with no prose to explain them.
var CLOUD_BUILD_BARE_BODY = 'Firmware: <generator link here>\n\n'
  + 'MYOPTIONS_H_START/\n\n/MYOPTIONS_H_END\n\nPLATFORMIO_INI_START/\n\n/PLATFORMIO_INI_END\n';

function requestCloudBuild() {
  // The button is disabled while a pin or name is wrong, but a handler can still be reached stale
  if (_multiMode || gCols.length > 1) { updateCloudBuildGate(); return; }
  if (gPinErrors > 0 || gNameError) { updateCloudBuildGate(); return; }
  // Opened here, in the click, so a fetch that finishes a moment later cannot be blocked as a popup.
  var win = window.open('', '_blank');
  var template = fetch(CLOUD_BUILD_TEMPLATE_URL).then(function (response) {
    if (!response.ok) throw new Error('HTTP ' + response.status);
    return response.text();
  }, function () { return CLOUD_BUILD_BARE_BODY; });

  Promise.all([cloudBuildBlocks(), template, buildShareUrl()]).then(function (results) {
    var body = assembleRequest(results[1], results[0], results[2]);
    var url = cloudBuildIssueUrl(body);
    // The limit is on the encoded URL, not on the body: every newline and space costs three bytes.
    if (url.length > CLOUD_BUILD_MAX_URL) openCloudBuildIssue(win, cloudBuildIssueUrl(null), body);
    else openCloudBuildIssue(win, url, null);
  });
}

function downloadFile(filename, text) {
  var el = document.createElement('a');
  el.setAttribute('href', 'data:text/plain;charset=utf-8,' + encodeURIComponent(text));
  el.setAttribute('download', filename);
  el.style.display = 'none';
  document.body.appendChild(el);
  el.click();
  document.body.removeChild(el);
}

// ============================================================
// Copy link (state -> encoded URL hash)
// ============================================================
function stateHash() {
  // * is input-only; & is written while multi mode is on with a single environment
  var prefix = (_multiMode && gCols.length === 1) ? '&' : '';
  return encodeStateFragment(JSON.stringify(serializeState())).then(function(hash) {
    return prefix + hash;
  });
}

function shareUrls() {
  return stateHash().then(function(hash) {
    return {
      canonical: CANONICAL_URL + '#' + hash,
      local: window.location.href.split('#')[0] + '#' + hash
    };
  });
}

// What gets copied, and written into myoptions.h: always the published page
function buildShareUrl() {
  return shareUrls().then(function(urls) { return urls.canonical; });
}

// Where this browser actually lives
function buildLocalUrl() {
  return shareUrls().then(function(urls) { return urls.local; });
}

// Never navigate with the canonical URL, or a local copy jumps to the live site
function updateAddressBar() {
  return shareUrls().then(function(urls) { window.location.href = urls.local; });
}

function pageBase() {
  return window.location.href.split('#')[0].split('?')[0];
}

function isLocalPage() {
  return pageBase() !== CANONICAL_URL;
}

var _checkUrlOnNext = false;   // set when a link is opened; the next panel update reports it
var _urlProblem = false;       // sticky until the page matches the payload again
var _urlRecovered = null;      // payload salvaged from a cut-short link, kept per page load
var _payloadFromUrl = null;    // decoded payload currently in the URL hash

var URL_WARNING_TEXT = 'The URL has a problem. Check the decoded JSON at the bottom of this page before making edits!';
var URL_INCOMPLETE_TEXT = 'The URL was incomplete so some elements are missing.';

// ============================================================
// Reveal JSON debug panel: the payload in the URL bar, and how the page differs
// ============================================================
function toggleJsonDebug() {
  var sec = genEl('json-section');
  if (!sec) return;
  var opening = sec.classList.contains('hidden');
  setJsonDebugOpen(opening);
  if (opening) updateJsonDebug();
}

function setJsonDebugOpen(open) {
  var sec = genEl('json-section');
  if (!sec) return;
  sec.classList.toggle('hidden', !open);
  var btn = genEl('json-toggle');
  if (btn) btn.textContent = open ? 'Hide JSON' : 'Reveal JSON';
}

function setUrlWarning(on, text) {
  var el = genEl('url-warning');
  if (!el) return;
  if (on && text) el.textContent = text;
  el.classList.toggle('hidden', !on);
}

// The fragment body, minus the leading * (extended unlock) and & (multi unlock), * first
function hashFragment() {
  var hash = window.location.hash;
  if (!hash || hash.length < 2) return { present: false, raw: '', starred: false, ampersanded: false };
  var body = hash.substring(1);
  var starred = body.charAt(0) === '*';
  if (starred) body = body.substring(1);
  var ampersanded = body.charAt(0) === '&';
  if (ampersanded) body = body.substring(1);
  return { present: body.length > 0, raw: body, starred: starred, ampersanded: ampersanded };
}

// The payload currently in the URL bar, or null when there is none (set by loadStateFromHash)
function stateFromHash() {
  return _payloadFromUrl;
}

// Bytes to text, backing off a cut inside a multi-byte character
function utf8Prefix(bin) {
  for (var cut = 0; cut < 4 && bin.length - cut > 0; cut++) {
    try {
      return decodeURIComponent(escape(bin.substring(0, bin.length - cut)));
    } catch (e) { /* one byte shorter */ }
  }
  return '';
}

// Close a truncated JSON text at the last point that still parses
function repairJsonPrefix(text) {
  var stack = [], cuts = [], inStr = false, esc = false, i, c;
  for (i = 0; i < text.length; i++) {
    c = text.charAt(i);
    if (inStr) {
      if (esc) esc = false;
      else if (c === '\\') esc = true;
      else if (c === '"') { inStr = false; cuts.push({ pos: i + 1, stack: stack.slice() }); }
      continue;
    }
    if (c === '"') { inStr = true; continue; }
    if (c === '{' || c === '[') { stack.push(c === '{' ? '}' : ']'); continue; }
    if (c === '}' || c === ']') { stack.pop(); cuts.push({ pos: i + 1, stack: stack.slice() }); continue; }
    if (c === ',') cuts.push({ pos: i, stack: stack.slice() });
  }

  // Longest candidate first: end of text when the last character can end a value, then each cut
  var tries = [];
  if (text.length && /["\}\]0-9el]/.test(text.charAt(text.length - 1))) {
    tries.push({ pos: text.length, stack: stack.slice() });
  }
  for (i = cuts.length - 1; i >= 0 && i >= cuts.length - 60; i--) tries.push(cuts[i]);

  for (i = 0; i < tries.length; i++) {
    var closers = tries[i].stack.slice().reverse().join('');
    var attempt = text.substring(0, tries[i].pos) + closers;
    try {
      var payload = JSON.parse(attempt);
      if (payload && typeof payload === 'object' && !Array.isArray(payload) && Object.keys(payload).length) {
        return { payload: payload, repaired: attempt };
      }
    } catch (e) { /* next candidate */ }
  }
  return null;
}

// Best effort from a cut-short fragment; null when nothing usable survives
function recoverStateFromHash() {
  var frag = hashFragment();
  if (!frag.present) return null;
  if (frag.raw.charAt(0) === STATE_COMPRESSED_PREFIX) return null;
  var raw, keep = 0;
  try { raw = decodeURIComponent(frag.raw); } catch (e) { return null; }

  while (keep < raw.length && /[A-Za-z0-9+/=]/.test(raw.charAt(keep))) keep++;
  var b64 = raw.substring(0, keep).replace(/=+$/, '');
  // Only whole 4-character groups: the partial tail carries bytes we cannot trust
  var whole = Math.floor(b64.length / 4) * 4;
  if (whole < 8) return null;

  var bin;
  try { bin = atob(b64.substring(0, whole)); } catch (e) { return null; }
  var text = utf8Prefix(bin);
  if (!text) return null;
  return repairJsonPrefix(text);
}

// Legacy co/cd + v and the newer cm map compare as the same shape
function normalizeStateForDiff(state) {
  if (!state || typeof state !== 'object') return state;
  var s = JSON.parse(JSON.stringify(state));
  // sv is the writer's mark, not state: sv 2 links are still the same shape
  delete s.sv;
  if (Array.isArray(s.envs)) {
    s.envs = s.envs.map(function(e) { return normalizeStateForDiff(e); });
    if (s.by && s.eu === undefined) s.eu = true;
    return s;
  }
  // A builder without eu is a pre-checkbox link: the updater was on
  if (s.by && s.eu === undefined) s.eu = true;
  if (s.dd && s.dn) delete s.dn;
  if (s.ad && s.an) delete s.an;
  var checks = [].concat(s.co || [], s.cd || []);
  if (checks.length) {
    s.cm = s.cm || {};
    checks.forEach(function(k) {
      if (s.cm[k] === undefined) {
        s.cm[k] = (s.v && s.v[k] !== undefined) ? s.v[k] : true;
      }
      if (s.v) delete s.v[k];
    });
    delete s.co;
    delete s.cd;
  }
  // A visible control with an unchecked optional/default box is stale DOM, not state
  if (s.v) {
    var checkedKeys = genAll('input[type="checkbox"][data-opt-for], input[type="checkbox"][data-def-item]');
    var optional = {};
    checkedKeys.forEach(function(chk) {
      optional[chk.dataset.optFor || chk.dataset.defItem] = true;
    });
    Object.keys(s.v).forEach(function(k) {
      if (optional[k] && !(s.cm && s.cm[k] !== undefined)) delete s.v[k];
    });
    if (!Object.keys(s.v).length) delete s.v;
  }
  return s;
}

// Keys whose value differs, descending into the pin and value maps
function stateDiffKeys(a, b) {
  var out = [];
  function walk(prefix, x, y) {
    var ax = Array.isArray(x), ay = Array.isArray(y);
    if (ax || ay) {
      var xn = ax ? x : [], yn = ay ? y : [];
      var len = Math.max(xn.length, yn.length);
      for (var i = 0; i < len; i++) {
        walk(prefix + '[' + i + ']', xn[i], yn[i]);
      }
      return;
    }
    var both = (Object.prototype.toString.call(x) === '[object Object]' &&
                Object.prototype.toString.call(y) === '[object Object]');
    if (both) {
      var seen = {};
      Object.keys(x).forEach(function(k) { seen[k] = true; });
      Object.keys(y).forEach(function(k) { seen[k] = true; });
      Object.keys(seen).forEach(function(k) { walk(prefix ? prefix + '.' + k : k, x[k], y[k]); });
      return;
    }
    // An empty value and an absent key both mean "nothing set"
    var sx = (x === undefined || x === '') ? '\u0000empty' : JSON.stringify(x);
    var sy = (y === undefined || y === '') ? '\u0000empty' : JSON.stringify(y);
    if (sx !== sy) out.push(prefix || '(root)');
  }
  walk('', a, b);
  return out;
}

// The payload text with the lines of `hits` in the span class given (json-err / json-note)
function jsonTextHtml(obj, hits, cls) {
  var keys = hits || [];
  var lines = [];
  function marked(path) {
    if (!cls) return false;
    for (var i = 0; i < keys.length; i++) {
      var k = keys[i];
      if (path === k) return true;
      if (path.indexOf(k) === 0 && (path.charAt(k.length) === '.' || path.charAt(k.length) === '[')) return true;
    }
    return false;
  }
  function push(path, text) {
    var body = text.replace(/&/g, '&').replace(/</g, '<').replace(/>/g, '>');
    lines.push(marked(path) ? '<span class="' + cls + '">' + body + '</span>' : body);
  }
  // Same layout as JSON.stringify(obj, null, 2), one path per line
  function emit(path, val, ind, lead, tail) {
    var isArr = Array.isArray(val);
    if (!(val !== null && typeof val === 'object')) { push(path, lead + JSON.stringify(val) + tail); return; }
    var names = isArr ? val.map(function(v, i) { return String(i); }) : Object.keys(val);
    if (!names.length) { push(path, lead + (isArr ? '[]' : '{}') + tail); return; }
    push(path, lead + (isArr ? '[' : '{'));
    for (var i = 0; i < names.length; i++) {
      var k = names[i];
      var cp = isArr ? path + '[' + k + ']' : (path ? path + '.' + k : k);
      var key = isArr ? '' : JSON.stringify(k) + ': ';
      emit(cp, val[k], ind + '  ', ind + '  ' + key, i === names.length - 1 ? '' : ',');
    }
    push(path, ind + (isArr ? ']' : '}') + tail);
  }
  emit('', obj, '', '', '');
  return lines.join('\n');
}

function updateJsonDebug() {
  var el = genEl('json-text');
  if (!el) return;
  var verdict = genEl('json-verdict');
  var hash = window.location.hash;
  var hasHash = !!(hash && hash.length > 1);
  var payload = stateFromHash();
  var salvaged = false;
  if (!payload && _urlRecovered) { payload = _urlRecovered; salvaged = true; }
  var current = serializeState();
  var loadCheck = _checkUrlOnNext;   // one shot, set when a link is opened
  _checkUrlOnNext = false;

  // A link that will not decode and had nothing worth salvaging
  if (hasHash && !payload) {
    _urlProblem = true;
    if (loadCheck) setJsonDebugOpen(true);
    el.textContent = '(the URL could not be decoded)';
    if (verdict) {
      verdict.textContent = 'URL payload is not readable';
      verdict.className = 'json-verdict bad big';
    }
    setUrlWarning(true, URL_WARNING_TEXT);
    return;
  }

  if (!payload) {
    _urlProblem = false;
    el.textContent = JSON.stringify(current, null, 2);
    if (verdict) {
      verdict.textContent = 'no state in the URL yet - this is what a button would write';
      verdict.className = 'json-verdict';
    }
    setUrlWarning(false);
    return;
  }

  var diff = stateDiffKeys(normalizeStateForDiff(payload), normalizeStateForDiff(current));
  // Yellow for payload errors, ok-verdict colour for page edits
  var errLines = salvaged || (diff.length && (_urlProblem || loadCheck));
  el.innerHTML = jsonTextHtml(payload, diff, errLines ? 'json-err' : 'json-note');
  var shown = diff.slice(0, 8).join(', ') + (diff.length > 8 ? ' +' + (diff.length - 8) + ' more' : '');

  // A cut-short link: what survived is applied, the rest is gone
  if (salvaged) {
    _urlProblem = true;
    if (loadCheck) setJsonDebugOpen(true);
    if (verdict) {
      verdict.textContent = 'URL was incomplete - the end of the link was lost'
        + (diff.length ? ' - errors: ' + shown : '');
      verdict.className = 'json-verdict bad big';
    }
    setUrlWarning(true, URL_INCOMPLETE_TEXT);
    return;
  }

  if (!diff.length) {
    _urlProblem = false;
    if (verdict) {
      verdict.textContent = 'URL payload matches the page';
      verdict.className = 'json-verdict ok';
    }
    setUrlWarning(false);
    return;
  }

  // A link that decoded but did not land raises the banner; later edits do not
  if (loadCheck) _urlProblem = true;
  if (loadCheck) setJsonDebugOpen(true);
  if (verdict) {
    verdict.textContent = (_urlProblem ? 'URL payload errors: ' : 'URL payload vs page: ') + shown;
    verdict.className = 'json-verdict bad' + (_urlProblem ? ' big' : '');
  }
  setUrlWarning(_urlProblem, URL_WARNING_TEXT);
}

// The share link is the published page; on failure hand the text over, never
// silently leave the address bar holding a link that will not work for anyone else
function copyLink() {
  buildShareUrl().then(function(url) {
    if (!navigator.clipboard) {
      updateAddressBar();
      window.prompt('Clipboard unavailable - copy this share link:', url);
      return;
    }

    navigator.clipboard.writeText(url).then(function() {
      updateAddressBar();
      showAlert('info', 'Share link copied (published generator page).', 2500);
    }, function() {
      updateAddressBar();
      window.prompt('Could not copy - here is the share link:', url);
    });
  });
}

// Same as before this change: the URL of the page this browser is on
function copyLocalLink() {
  buildLocalUrl().then(function(url) {
    if (!navigator.clipboard) {
      updateAddressBar();
      window.prompt('Clipboard unavailable - copy this local link:', url);
      return;
    }

    navigator.clipboard.writeText(url).then(function() {
      updateAddressBar();
      showAlert('info', 'Local link copied (it only opens on this machine).', 2500);
    }, function() {
      updateAddressBar();
      window.prompt('Could not copy - here is the local link:', url);
    });
  });
}

// ============================================================
// Stable item identity: define first, then the pins that name the hardware,
// then the display name (legacy links only).
// ============================================================
function pinsSignature(item) {
  if (!item || !item.pins) return '';
  var pins = (typeof item.pins === 'string') ? [item.pins] : item.pins;
  return pins.join('/');
}

function itemKey(item) {
  if (item.define) return item.define;
  var sig = pinsSignature(item);
  if (sig) return sig;
  return item.name || '';
}

function findItemIndex(items, key) {
  if (!key) return -1;
  var idx = items.findIndex(function(item) { return item.define && item.define === key; });
  if (idx < 0) idx = items.findIndex(function(item) { return pinsSignature(item) === key; });
  if (idx < 0) idx = items.findIndex(function(item) { return item.name === key; });
  return idx;
}

// { pinName: true } for every pin the state gives a non-empty value
function pinValuesByName(p) {
  var out = {};
  if (!p) return out;
  Object.keys(p).forEach(function(key) {
    if (String(p[key]).trim() === '') return;
    var bar = key.indexOf('|');
    out[bar >= 0 ? key.substring(bar + 1) : key] = true;
  });
  return out;
}

function itemHasPinValue(item, pinValues) {
  if (!item.pins) return false;
  var pins = (typeof item.pins === 'string') ? [item.pins] : item.pins;
  return pins.some(function(name) { return pinValues[name] === true; });
}

// A display/audio define can be shared (e.g. SH1106 sizes), so its name stays when not unique
function defineIsUnique(items, def) {
  if (!def) return false;
  var n = 0;
  items.forEach(function(it) { if (it.define === def) n++; });
  return n === 1;
}

// ============================================================
// State serialization / deserialization
// ============================================================
function serializeEnvState() {
  var state = {};

  // Board: name only (no positional index)
  var boardSel = genEl('board-sel');
  if (boardSel) {
    var _bi = parseInt(boardSel.value);
    if (gData.boards[_bi]) state.bn = gData.boards[_bi].name;
  }

  // Display: a unique define replaces the name, otherwise keep both for resolution
  var dspSel = genEl('dsp-sel');
  if (dspSel) {
    var _di = parseInt(dspSel.value);
    var _dspItems = gData.display.slice(1);
    if (_dspItems[_di]) {
      if (defineIsUnique(_dspItems, _dspItems[_di].define)) {
        state.dd = _dspItems[_di].define;
      } else {
        if (_dspItems[_di].define) state.dd = _dspItems[_di].define;
        state.dn = _dspItems[_di].name;
      }
    }
  }

  // Audio: a unique define replaces the name, otherwise keep both for resolution
  var audSel = genEl('aud-sel');
  if (audSel) {
    var _ai = parseInt(audSel.value);
    var _audItems = gData.audio.slice(1);
    if (_audItems[_ai]) {
      if (defineIsUnique(_audItems, _audItems[_ai].define)) {
        state.ad = _audItems[_ai].define;
      } else {
        if (_audItems[_ai].define) state.ad = _audItems[_ai].define;
        state.an = _audItems[_ai].name;
      }
    }
  }

  // Checked input items — define, else pins signature, else name
  var ci = [];
  gData.input.slice(1).forEach(function(item, idx) {
    var chk = genEl('input-section-item-' + idx + '-chk');
    if (chk && chk.checked) ci.push(itemKey(item));
  });
  if (ci.length) state.ci = ci;

  // Checked peripheral items
  var cp = [];
  gData.peripherals.slice(1).forEach(function(item, idx) {
    var chk = genEl('peripherals-section-item-' + idx + '-chk');
    if (chk && chk.checked) cp.push(itemKey(item));
  });
  if (cp.length) state.cp = cp;

  // Checked SPI buses (only save checked ones — unchecked = no SPI data)
  var cs = [];
  genAll('input[type="checkbox"][data-spi-bus]').forEach(function(chk) {
    if (chk.checked) cs.push(chk.dataset.spiBus);
  });
  if (cs.length) state.cs = cs;

  // Checked optional sub-define checkboxes (the per-define "include" toggle)
  var co = [];
  genAll('input[type="checkbox"][data-opt-for]').forEach(function(chk) {
    if (chk.checked) co.push(chk.dataset.optFor);
  });

  // Checked default items (by define name)
  var cd = [];
  genAll('input[type="checkbox"][data-def-item]').forEach(function(chk) {
    if (!chk.checked) return;
    cd.push(chk.dataset.defItem);
  });

  // The Firmware File name travels at the env level, not in the value map
  var fnValue = textControlValue('FIRMWARE_NAME');
  if (fnValue) state.fn = fnValue;

  // Pin values by define, blanks included so decode can clear a pin
  var pinEntries = [];
  genAll('input[data-type="pin"]').forEach(function(el) {
    if (!isElementVisible(el)) return;
    var pinKey = el.dataset.define || el.dataset.pin;
    if (!pinKey) return;
    pinEntries.push({ key: pinKey, scope: el.dataset.scope || '', value: el.value });
  });
  var pinCount = {};
  pinEntries.forEach(function(e) { pinCount[e.key] = (pinCount[e.key] || 0) + 1; });
  var p = {};
  pinEntries.forEach(function(e) {
    // A define held by one input needs no scope; a repeated one is stored per scope
    p[pinCount[e.key] > 1 ? e.scope + '|' + e.key : e.key] = e.value;
  });
  if (Object.keys(p).length) state.p = p;

  // All visible non-pin define values (selects, radios, text/number inputs)
  var v = {};
  var _skipIds = { 'board-sel': 1, 'dsp-sel': 1, 'aud-sel': 1 };
  genAll('select[data-define]').forEach(function(sel) {
    if (_skipIds[sel.id]) return;
    if (isElementVisible(sel)) v[sel.dataset.define] = sel.value;
  });
  genAll('input[type="radio"][data-define]:checked').forEach(function(rad) {
    if (isElementVisible(rad)) v[rad.dataset.define] = rad.value;
  });
  genAll('input[data-define]').forEach(function(inp) {
    if (inp.type === 'radio' || inp.type === 'checkbox') return;
    if (isFirmwareFileField(inp.dataset.define)) return;   // travels as fn / by
    if (inp.dataset.type === 'pin') return;
    if (isElementVisible(inp)) v[inp.dataset.define] = inp.value;
  });
  // Checked defines travel once: string value when a control supplies it, true for pins and flags
  var checked = co.concat(cd);
  if (checked.length) {
    var cm = {};
    checked.forEach(function(defName) {
      if (Object.prototype.hasOwnProperty.call(cm, defName)) return;
      cm[defName] = Object.prototype.hasOwnProperty.call(v, defName) ? v[defName] : true;
      delete v[defName];
    });
    state.cm = cm;
  }
  if (Object.keys(v).length) state.v = v;

  // Extra custom text (enabled flag + text)
  var xChk = genEl('extra-defines-chk');
  var xTxt = genEl('extra-defines-text');
  if (xChk && xChk.checked) state.xe = true;
  if (xTxt && xTxt.value && xTxt.value.trim() !== '') state.xd = xTxt.value;

  return state;
}

// sv 3 always: flat for one environment, envs[] for multi (the reader looks for envs)
function serializeState() {
  var by = builderNameValue();
  var eu = updaterChecked();
  var envs = gCols.map(function(col) { return withCol(col, serializeEnvState); });
  if (gCols.length > 1) {
    var multi = { sv: 3 };
    if (by) { multi.by = by; multi.eu = eu; }
    multi.envs = envs;
    return multi;
  }
  var state = { sv: 3 };
  var first = envs[0] || {};
  Object.keys(first).forEach(function(k) { state[k] = first[k]; });
  if (by) { state.by = by; state.eu = eu; }
  return state;
}

// The User Defaults slice of an env state (the + button copies only this)
function defaultsDefines() {
  var names = {};
  var meta = getSectionMeta(gData.defaults);
  meta.items.forEach(function(item) { if (item && item.define) names[item.define] = true; });
  return names;
}

function defaultsStateOf(env) {
  var names = defaultsDefines();
  var out = {};
  if (env.bn) out.bn = env.bn;
  var cd = (env.cd || []).filter(function(k) { return names[k]; });
  if (cd.length) out.cd = cd;
  var cm = {};
  Object.keys(env.cm || {}).forEach(function(k) { if (names[k]) cm[k] = env.cm[k]; });
  if (Object.keys(cm).length) out.cm = cm;
  return out;
}

// + clones the clicked column's board and User Defaults into a new column beside it
function addEnvColumn(col) {
  if (!col) return Promise.resolve();
  var fresh = defaultsStateOf(withCol(col, serializeEnvState));
  _multiMode = true;
  var newCol = addColumnDom(gCols.indexOf(col) + 1);
  applyEnvMode();
  return applyEnvState(newCol, fresh).then(function() {
    validateAllPins();
    applyEnvMode();
    updatePreview();
  });
}

function removeEnvColumn(col) {
  if (!col || gCols.length <= 1) return Promise.resolve();
  var idx = gCols.indexOf(col);
  if (idx < 0) return Promise.resolve();
  gCols.splice(idx, 1);
  if (col.root.parentNode) col.root.parentNode.removeChild(col.root);
  applyEnvMode();
  validateAllPins();
  updatePreview();
  return Promise.resolve();
}

var gDefaultsStash = null;   // the User Defaults a Copy All took, page-local
var gDefaultsSource = null;  // the column that Copy All came from, kept lit

// Copy All: the same slice of the state the + button clones
function copyDefaults(col) {
  if (!col) return;
  var slice = defaultsStateOf(withCol(col, serializeEnvState));
  gDefaultsStash = { cd: slice.cd || [], cm: slice.cm || {} };
  gDefaultsSource = col;
  refreshDefaultsNav();
}

// Paste All: blank this column's User Defaults, then apply the stash like a state
function pasteDefaults(col) {
  if (!col || !gDefaultsStash) return;
  var stash = gDefaultsStash;
  withCol(col, function() {
    genAll('#defaults-section input[type="checkbox"][data-def-item]').forEach(function(chk) {
      chk.checked = false;
      var item = chk.closest('.default-item');
      var ctrl = item ? item.querySelector('.default-item-ctrl') : null;
      if (ctrl) ctrl.classList.add('hidden');
      var lbl = chk.nextElementSibling;
      if (lbl) lbl.style.color = '';
    });
    applyStateNew({ cd: stash.cd, cm: stash.cm });
  });
  updatePreview();
}

function refreshDefaultsNav() {
  var armed = !!gDefaultsStash;
  document.querySelectorAll('.defaults-nav').forEach(function(nav) {
    nav.classList.toggle('armed', armed);
    var btn = nav.querySelector('.defaults-copy');
    var host = nav.closest('.env-column');
    if (btn) btn.classList.toggle('copied', armed && !!host && host.__col === gDefaultsSource);
  });
}

// Move an environment one place left or right: DOM order and gCols move together
function moveEnvColumn(col, dir) {
  var idx = gCols.indexOf(col);
  var to = idx + dir;
  if (idx < 0 || to < 0 || to >= gCols.length) return;
  var wrap = genEl('env-columns');
  var other = gCols[to].root;
  wrap.insertBefore(col.root, dir < 0 ? other : other.nextSibling);
  gCols.splice(idx, 1);
  gCols.splice(to, 0, col);
  applyEnvMode();
  validateAllPins();
  updatePreview();
}

// A pasted link, a #fragment or the bare code: everything after a # is the code
function pastedFragment(text) {
  var v = String(text || '').trim();
  var hash = v.indexOf('#');
  if (hash >= 0) v = v.substring(hash + 1);
  while (v.charAt(0) === '*' || v.charAt(0) === '&') v = v.substring(1);
  return v;
}

// A single-environment link pasted into FIRMWARE_NAME and entered replaces that column
function tryImportColumn(col, ctl) {
  var code = pastedFragment(ctl.value);
  if (code.length < 8) return;
  decodeStateFragment(code).then(function(state) {
    if (!state || Array.isArray(state.envs)) return;
    importColumnState(col, state);
  }, function() { /* an ordinary name, not a link */ });
}

function importColumnState(col, state) {
  var idx = gCols.indexOf(col);
  if (idx < 0) return Promise.resolve();
  gCols.splice(idx, 1);
  if (col.root.parentNode) col.root.parentNode.removeChild(col.root);
  var newCol = addColumnDom(idx);
  applyEnvMode();
  return applyEnvState(newCol, state).then(function() {
    validateAllPins();
    applyEnvMode();
    updatePreview();
    showAlert('info', 'Profile imported into this environment.', 2500);
  });
}

var _stateGen = 0;

function loadStateFromHash() {
  var gen = ++_stateGen;
  _urlRecovered = null;
  _payloadFromUrl = null;
  _payloadBuilder = '';
  _payloadUpdater = false;
  var frag = hashFragment();
  if (!frag.present) {
    _urlStarred = false;
    _urlAmp = false;
    _multiMode = false;
    buildPageWith(1);
    withCol(gCols[0], function() { onBoardChange(true); });
    updatePreview();
    return Promise.resolve();
  }
  _urlStarred = frag.starred;
  _urlAmp = frag.ampersanded;
  return decodeStateFragment(frag.raw).then(function(state) {
    if (gen !== _stateGen) return;
    _payloadFromUrl = state;
    var envs = Array.isArray(state.envs) ? state.envs : [state];
    _multiMode = _urlAmp || envs.length > 1;
    _payloadBuilder = stateBuilder(state);
    _payloadUpdater = stateUpdater(state);
    buildPageWith(envs.length);
    _checkUrlOnNext = true;
    applyState(state, gen);
  }).catch(function(err) {
    if (gen !== _stateGen) return;
    // A cut-short legacy link still carries a prefix worth applying
    var salvaged = recoverStateFromHash();
    _checkUrlOnNext = true;
    if (salvaged) {
      console.warn('State in the URL hash was incomplete; recovered what survived.', err);
      _urlRecovered = salvaged.payload;
      var recoveredEnvs = Array.isArray(salvaged.payload.envs) ? salvaged.payload.envs : [salvaged.payload];
      _multiMode = _urlAmp || recoveredEnvs.length > 1;
      buildPageWith(recoveredEnvs.length);
      applyState(salvaged.payload, gen);
      return;
    }
    console.warn('Could not load state from URL hash:', err);
    _multiMode = false;
    buildPageWith(1);
    withCol(gCols[0], function() { onBoardChange(true); });
    updatePreview();
  });
}

function applyState(state, gen) {
  var envStates = Array.isArray(state.envs) ? state.envs : [state];
  var binp = document.getElementById('builder-name');
  if (binp) binp.value = stateBuilder(state);
  var uchk = document.getElementById('enable-updater');
  if (uchk) uchk.checked = stateUpdater(state);
  refreshBuilderVisibility();
  applyEnvMode();
  var chain = Promise.resolve();
  envStates.forEach(function(envState, idx) {
    chain = chain.then(function() {
      if (gen !== undefined && gen !== _stateGen) return;
      var col = gCols[idx];
      if (col) return applyEnvState(col, envState || {}, gen);
    });
  });
  return chain.then(function() {
    if (gen !== undefined && gen !== _stateGen) return;
    validateAllPins();
    refreshBuilderVisibility();
    updatePreview();
  });
}

function applyEnvState(col, state, gen) {
  return withCol(col, function() {
    var resolvedBoardIdx = 0;
    if (state.bn) {
      var nameIdx = gData.boards.findIndex(function(b) { return b.name === state.bn; });
      if (nameIdx >= 0) resolvedBoardIdx = nameIdx;
    }
    var boardSel = genEl('board-sel');
    if (boardSel) boardSel.value = resolvedBoardIdx;
    var boardEntry = gData.boards[resolvedBoardIdx];
    return loadBoardFor(col, boardEntry).then(function() {
      return withCol(col, function() {
        if (gen !== undefined && gen !== _stateGen) return;
        updateBoardImageArea();
        updateSPISections();

        // Display: resolve by define + name
        if (state.dd !== undefined || state.dn !== undefined) {
          var dspSel = genEl('dsp-sel');
          if (dspSel) {
            var _dsp = gData.display.slice(1);
            var dspIdx = -1;
            if (state.dd && state.dn) dspIdx = _dsp.findIndex(function(d) { return d.define === state.dd && d.name === state.dn; });
            if (dspIdx < 0 && state.dn) dspIdx = _dsp.findIndex(function(d) { return d.name === state.dn; });
            if (dspIdx < 0 && state.dd) dspIdx = _dsp.findIndex(function(d) { return d.define === state.dd; });
            if (dspIdx >= 0) dspSel.value = dspIdx;
            onDisplayChange();
          }
        } else {
          onDisplayChange();
        }

        // Audio: resolve by define + name
        if (state.ad !== undefined || state.an !== undefined) {
          var audSel = genEl('aud-sel');
          if (audSel) {
            var _aud = gData.audio.slice(1);
            var audIdx = -1;
            if (state.ad && state.an) audIdx = _aud.findIndex(function(a) { return a.define === state.ad && a.name === state.an; });
            if (audIdx < 0 && state.an) audIdx = _aud.findIndex(function(a) { return a.name === state.an; });
            if (audIdx < 0 && state.ad) audIdx = _aud.findIndex(function(a) { return a.define === state.ad; });
            if (audIdx >= 0) audSel.value = audIdx;
            onAudioChange();
          }
        } else {
          onAudioChange();
        }

        applyStateNew(state);
      });
    });
  });
}

// ---- Compact format restore ----
function applyStateNew(state) {
  // 0. Check SPI buses (cs = array of checked bus letters, e.g. ["A","B"])
  if (state.cs) {
    state.cs.forEach(function(bus) {
      var chk = genEl('spi-chk-' + bus);
      if (!chk) return;
      chk.checked = true;
      var pinsWrap = genEl('spi-pins-' + bus);
      if (pinsWrap) pinsWrap.classList.remove('hidden');
      var nl = chk.nextElementSibling;
      if (nl && nl.tagName === 'SPAN') nl.style.color = '#fff';
    });
  }

  // Helper: reveal a checked check-item body
  function revealItem(itemId) {
    var chk = genEl(itemId + '-chk');
    if (!chk) return;
    chk.checked = true;
    var body = genEl(itemId + '-body');
    if (body && body.children.length > 0) {
      body.classList.remove('hidden');
      var nl = chk.nextElementSibling;
      if (nl && nl.tagName === 'SPAN') nl.style.color = '#fff';
    }
  }

  // 0b. An item without a define is identified by its pins, so a pin value implies the item
  var pinValues = pinValuesByName(state.p);
  gData.input.slice(1).forEach(function(item, idx) {
    if (item.define) return;   // identified by state.ci
    if (itemHasPinValue(item, pinValues)) revealItem('input-section-item-' + idx);
  });
  gData.peripherals.slice(1).forEach(function(item, idx) {
    if (item.define) return;   // identified by state.cp
    if (itemHasPinValue(item, pinValues)) revealItem('peripherals-section-item-' + idx);
  });

  // 1. Check input items by define, pins signature or legacy name
  if (state.ci) {
    state.ci.forEach(function(key) {
      var idx = findItemIndex(gData.input.slice(1), key);
      if (idx >= 0) revealItem('input-section-item-' + idx);
    });
  }

  // 2. Check peripheral items by define, pins signature or legacy name
  if (state.cp) {
    state.cp.forEach(function(key) {
      var idx = findItemIndex(gData.peripherals.slice(1), key);
      if (idx >= 0) revealItem('peripherals-section-item-' + idx);
    });
  }

  // 3. Checked defines: legacy co/cd arrays plus the newer cm map
  var optDefs = (state.co || []).slice();
  var defDefs = (state.cd || []).slice();
  if (state.cm) {
    Object.keys(state.cm).forEach(function(defName) {
      optDefs.push(defName);
      defDefs.push(defName);
    });
  }

  // 3a. Optional sub-define checkboxes
  optDefs.forEach(function(defName) {
    genAll('input[type="checkbox"][data-opt-for="' + defName + '"]').forEach(function(chk) {
      chk.checked = true;
      var cell = chk.closest('.ctrl-cell');
      var ctrlDiv = cell ? cell.querySelector('div[id]') : null;
      var lbl = chk.closest('.opt-label');
      if (ctrlDiv) ctrlDiv.classList.remove('hidden');
      if (lbl) lbl.classList.add('checked');
    });
  });

  // 3b. Default items
  defDefs.forEach(function(defName) {
    var chk = genOne('input[type="checkbox"][data-def-item="' + defName + '"]');
    if (!chk) return;
    chk.checked = true;
    var defItem = chk.closest('.default-item');
    var ctrlDiv = defItem ? defItem.querySelector('.default-item-ctrl') : null;
    if (ctrlDiv) ctrlDiv.classList.remove('hidden');
    var lbl = chk.nextElementSibling;
    if (lbl) lbl.style.color = '#fff';
  });

  // 5. Apply pin values - plain define key, or scope|define when the define repeats
  if (state.p) {
    var pinEls = Array.prototype.slice.call(genAll('input[data-type="pin"]'));
    Object.keys(state.p).forEach(function(rawKey) {
      var bar = rawKey.indexOf('|');
      var scope = bar >= 0 ? rawKey.substring(0, bar) : '';
      var pinName = bar >= 0 ? rawKey.substring(bar + 1) : rawKey;
      pinEls.forEach(function(el) {
        if ((el.dataset.define || el.dataset.pin) !== pinName) return;
        if (scope !== '' && (el.dataset.scope || '') !== scope) return;
        el.value = state.p[rawKey];
      });
    });
  }

  // 6. Apply non-pin values from v and the string entries of cm
  var values = {};
  if (state.v) Object.keys(state.v).forEach(function(k) { values[k] = state.v[k]; });
  if (state.cm) Object.keys(state.cm).forEach(function(k) {
    if (typeof state.cm[k] === 'string') values[k] = state.cm[k];
  });
  if (Object.keys(values).length) {
    Object.keys(values).forEach(function(defName) {
      var val = String(values[defName]);
      genAll('select[data-define="' + defName + '"]')
        .forEach(function(sel) {
          // An option dropped from a JSON must not leave the control lying about its value
          var has = Array.prototype.some.call(sel.options, function(o) { return o.value === val; });
          if (has) sel.value = val;
        });
      genAll('input[type="radio"][data-define="' + defName + '"]')
        .forEach(function(rad) { rad.checked = (rad.value === val); });
      genAll('input[data-define="' + defName + '"]:not([type="radio"]):not([type="checkbox"]):not([data-type="pin"])')
        .forEach(function(inp) { inp.value = val; });
    });
  }

  // 7. Extra custom text (xe = enabled flag, xd = text)
  var xChk = genEl('extra-defines-chk');
  var xCtrl = genEl('extra-defines-ctrl');
  var xTxt = genEl('extra-defines-text');
  var xText = (typeof state.xd === 'string') ? state.xd : '';
  var hasXText = xText.trim() !== '';

  if (xTxt && typeof state.xd === 'string') {
    xTxt.value = xText;
  }

  if (xChk && (state.xe || hasXText)) {
    xChk.checked = true;
    if (xCtrl) xCtrl.classList.remove('hidden');
    var xLbl = xChk.nextElementSibling;
    if (xLbl) xLbl.style.color = '#fff';
  }

  // FIRMWARE_NAME travels as fn; older links carried it inside v
  if (typeof state.fn === 'string' && state.fn !== '') setDefineValue('FIRMWARE_NAME', state.fn);
}

// ============================================================
// Board zoom
// ============================================================
function openZoom(src) {
  var overlay = genEl('zoom-overlay');
  var img = genEl('zoom-img');
  img.src = src;
  overlay.classList.remove('hidden');
}

function closeZoom() {
  genEl('zoom-overlay').classList.add('hidden');
}

// ============================================================
// Help popup
// ============================================================
function showHelp(defineName, comment) {
  genEl('help-define-name').textContent = defineName;

  // Linkify URLs in comment
  var html = comment.replace(/(https?:\/\/[^\s)]+)/g, function(url) {
    return '<a href="' + url + '" target="_blank" rel="noopener">' + url + '</a>';
  });
  genEl('help-text').innerHTML = html;
  genEl('help-overlay').classList.remove('hidden');
}

function closeHelp(event, force) {
  if (force || (event && event.target === genEl('help-overlay'))) {
    genEl('help-overlay').classList.add('hidden');
  }
}

// ============================================================
// Alert system
// ============================================================
var _alertTimer = null;
function showAlert(type, msg, duration) {
  var bar = genEl('alert-bar');
  bar.className = type;
  bar.textContent = msg;
  bar.classList.remove('hidden');
  bar.onclick = function() { bar.classList.add('hidden'); };
  if (_alertTimer) clearTimeout(_alertTimer);
  if (duration) {
    _alertTimer = setTimeout(function() { bar.classList.add('hidden'); }, duration);
  }
}

// ============================================================
// Initial page load trigger
// ============================================================
// (The Promise.all above triggers buildPage and then loadStateFromHash)
