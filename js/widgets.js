/* Widget layer — every widget in the mockup as a render function.
   Each takes the app state and returns an HTML string. */

const ICONS = {
  search: '<circle cx="11" cy="11" r="7"/><path d="M21 21l-4.35-4.35"/>',
  sliders: '<path d="M4 7h9M17 7h3M4 12h3M11 12h9M4 17h9M17 17h3"/><circle cx="15" cy="7" r="2"/><circle cx="9" cy="12" r="2"/><circle cx="15" cy="17" r="2"/>',
  settings: '<circle cx="12" cy="12" r="3"/><path d="M12 3v2.5M12 18.5V21M3 12h2.5M18.5 12H21M5.6 5.6l1.8 1.8M16.6 16.6l1.8 1.8M18.4 5.6l-1.8 1.8M7.4 16.6l-1.8 1.8"/>',
  "chevron-down": '<path d="M6 9l6 6 6-6"/>',
  "chevron-right": '<path d="M9 6l6 6-6 6"/>',
  play: '<path d="M8 5.5 19 12 8 18.5z"/>',
  pause: '<rect x="7.5" y="5" width="3.6" height="14" rx="1.1"/><rect x="12.9" y="5" width="3.6" height="14" rx="1.1"/>',
  prev: '<path d="M19 5.5v13L9 12z"/><rect x="4.5" y="5.5" width="2" height="13" rx="1"/>',
  next: '<path d="M5 5.5v13L15 12z"/><rect x="17.5" y="5.5" width="2" height="13" rx="1"/>',
  shuffle: '<path d="M16 4h4v4M4 20 20 4M20 16v4h-4M15 15l5 5M4 4l5 5"/>',
  repeat: '<path d="M17 2l4 4-4 4M3 11V9a4 4 0 0 1 4-4h14M7 22l-4-4 4-4M21 13v2a4 4 0 0 1-4 4H3"/>',
  "repeat-one": '<path d="M17 2l4 4-4 4M3 11V9a4 4 0 0 1 4-4h14M7 22l-4-4 4-4M21 13v2a4 4 0 0 1-4 4H3"/><path d="M11.5 10.5h1v4"/>',
  heart: '<path d="M20.8 4.6a5.5 5.5 0 0 0-7.8 0L12 5.7l-1-1.1a5.5 5.5 0 0 0-7.8 7.8L12 21l8.8-8.6a5.5 5.5 0 0 0 0-7.8z"/>',
  minus: '<path d="M5 12h14"/>',
  plus: '<path d="M12 5v14M5 12h14"/>'
};

const FILLED = new Set(["play", "pause", "prev", "next"]);

function icon(name, size) {
  const filled = FILLED.has(name);
  return `<svg class="i" width="${size || 16}" height="${size || 16}" viewBox="0 0 24 24" aria-hidden="true" focusable="false" fill="${filled ? "currentColor" : "none"}" stroke="${filled ? "none" : "currentColor"}" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">${ICONS[name] || ""}</svg>`;
}

function esc(value) {
  return String(value)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function grad(cover) {
  return `linear-gradient(140deg, ${cover[0]}, ${cover[1]})`;
}

function fmt(seconds) {
  const s = Math.max(0, Math.floor(seconds));
  return `${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")}`;
}

function fmtLong(seconds) {
  const total = Math.round(seconds / 60);
  const hours = Math.floor(total / 60);
  const mins = total % 60;
  return hours ? `${hours} hr ${mins} min` : `${mins} min`;
}

function filteredTracks(state) {
  const q = state.query.trim().toLowerCase();
  return TRACKS.map((track, i) => ({ track, i })).filter(({ track }) => {
    if (!q) return true;
    return [track.title, track.artist, track.album, track.genre]
      .some((v) => v.toLowerCase().includes(q));
  });
}

const W = {
  /* ---------------------------------------------------------- StatusBar */
  statusBar() {
    const menus = ["File", "Edit", "View", "Playback", "Layout"];
    return `
      <div class="sb-brand"><span class="sb-logo"></span><span class="sb-name">fooyin</span></div>
      <nav class="sb-menu">${menus.map((m) => `<button class="sb-menu-item">${m}</button>`).join("")}</nav>
      <div class="sb-right">
        <button class="icon-btn" title="Search">${icon("search", 16)}</button>
        <button class="icon-btn" title="Layout editor">${icon("sliders", 16)}</button>
        <button class="icon-btn" title="Preferences">${icon("settings", 16)}</button>
      </div>`;
  },

  /* --------------------------------------------------------- LibraryTree */
  libraryTree(state) {
    return `
      <div class="lib-cap">Library</div>
      <label class="field">
        ${icon("search", 15)}
        <input id="lib-search" type="search" placeholder="Search library" value="${esc(state.libQuery)}" autocomplete="off" spellcheck="false">
      </label>
      <div class="tree" id="tree">${W.treeRows(state)}</div>`;
  },

  treeRows(state) {
    return [
      `<div class="tree-row is-root ${state.libNode === "all" ? "is-active" : ""}" data-act="node" data-node="all">
        <span class="tree-chev">${icon("chevron-down", 12)}</span>
        <span class="tree-label">All Music</span>
        <span class="tree-count">1,284</span>
      </div>`,
      ...LIBRARY_NODES.map(([id, label, count]) => `
        <div class="tree-row ${state.libNode === id ? "is-active" : ""}" data-act="node" data-node="${id}">
          <span class="tree-chev">${icon("chevron-right", 12)}</span>
          <span class="tree-label">${label}</span>
          <span class="tree-count">${count.toLocaleString()}</span>
        </div>`)
    ].join("");
  },

  /* ------------------------------------------------------------ SearchBar */
  searchBar(state) {
    return `
      <div class="srch-row">
        <label class="field">
          ${icon("search", 16)}
          <input id="srch-input" type="search" placeholder="Search playlist" value="${esc(state.query)}" autocomplete="off" spellcheck="false">
        </label>
        <span class="srch-meta" id="srch-meta">${W.searchMeta(state)}</span>
      </div>`;
  },

  searchMeta(state) {
    const list = filteredTracks(state);
    const secs = list.reduce((total, { track }) => total + track.duration, 0);
    return `${list.length} tracks · ${fmtLong(secs)}`;
  },

  /* ------------------------------------------------------------- Playlist */
  playlist(state) {
    return `
      <div class="pl-head">
        <span>#</span><span>Title</span><span>Artist</span><span>Album</span><span>Time</span>
      </div>
      <div class="pl-body" id="plrows">${W.trackRows(state)}</div>`;
  },

  trackRows(state) {
    const list = filteredTracks(state);
    if (!list.length) {
      return `<div class="pl-empty">No tracks match “${esc(state.query.trim())}”</div>`;
    }
    return list.map(({ track, i }) => {
      const isPlaying = i === state.index;
      const isSelected = i === state.selected;
      const cls = ["pl-row", i % 2 ? "is-alt" : "", isPlaying ? "is-playing" : "", isSelected ? "is-selected" : ""]
        .filter(Boolean).join(" ");
      return `
        <div class="${cls}" data-act="track" data-i="${i}" tabindex="0">
          <span class="pl-num">${isPlaying ? '<span class="eq"><i></i><i></i><i></i></span>' : i + 1}</span>
          <span class="pl-title">${esc(track.title)}</span>
          <span class="pl-artist">${esc(track.artist)}</span>
          <span class="pl-album">${esc(track.album)}</span>
          <span class="pl-time">${fmt(track.duration)}</span>
        </div>`;
    }).join("");
  },

  /* --------------------------------------------------------- SelectionInfo */
  selectionInfo(state) {
    const t = TRACKS[state.selected];
    return `
      <div class="sel">
        <div class="sel-top">
          <div class="sel-art" style="background:${grad(t.cover)}"></div>
          <div class="sel-meta">
            <span class="sel-title">${esc(t.title)}</span>
            <span class="sel-sub">${esc(t.artist)} · ${esc(t.album)}</span>
          </div>
        </div>
        <div class="sel-div"></div>
        <div class="sel-kv"><span class="sel-k">Format</span><span class="sel-v">${esc(t.format)} ${esc(t.depth)} · ${esc(t.rate)}</span></div>
        <div class="sel-kv"><span class="sel-k">Plays</span><span class="sel-v">${t.plays}</span></div>
      </div>`;
  },

  /* --------------------------------------------------------------- Lyrics */
  lyrics() {
    return `
      <div class="lyr-cap">Lyrics</div>
      <div class="lyr-viewport">
        <div class="lyr-list" id="lyr-list">
          ${LYRICS.map((line) => `<div class="lyr-line">${esc(line)}</div>`).join("")}
        </div>
      </div>`;
  },

  /* --------------------------------------------------------- ArtworkPanel */
  artwork(state) {
    const t = TRACKS[state.index];
    return `<div class="art-cover" style="background:${grad(t.cover)}"></div>`;
  },

  /* ------------------------------------------------------------ PlayerBar */
  playerBar(state) {
    return `${W.nowPlaying(state)}
      <div class="pb-center">
        ${W.playerControls(state)}
        ${W.seekBar(state)}
      </div>
      ${W.volumeControls(state)}`;
  },

  nowPlaying(state) {
    const t = TRACKS[state.index];
    return `
      <div class="pb-left">
        <span class="pb-art" id="pb-art" style="background:${grad(t.cover)}"></span>
        <span class="pb-meta">
          <span class="pb-title" id="pb-title">${esc(t.title)}</span>
          <span class="pb-artist" id="pb-artist">${esc(t.artist)}</span>
        </span>
      </div>`;
  },

  playerControls(state) {
    return `
      <div class="pc">
        <button class="icon-btn pc-btn ${state.shuffle ? "is-on" : ""}" data-act="shuffle" title="Shuffle">${icon("shuffle", 16)}</button>
        <button class="icon-btn pc-btn" data-act="prev" title="Previous">${icon("prev", 17)}</button>
        <button class="pc-play" id="btn-play" data-act="playpause" title="Play / Pause" aria-label="Play or pause">${state.playing ? icon("pause", 18) : icon("play", 18)}</button>
        <button class="icon-btn pc-btn" data-act="next" title="Next">${icon("next", 17)}</button>
        <button class="icon-btn pc-btn ${state.repeat ? "is-on" : ""}" data-act="repeat" title="Repeat">${icon(state.repeat === 2 ? "repeat-one" : "repeat", 16)}</button>
      </div>`;
  },

  seekBar(state) {
    const t = TRACKS[state.index];
    return `
      <div class="seek">
        <span class="seek-time" id="seek-cur">${fmt(state.position)}</span>
        <div class="seek-track" id="seek-track" role="slider" aria-label="Seek" aria-valuemin="0" aria-valuemax="${t.duration}" tabindex="0">
          <div class="seek-fill" id="seek-fill"></div>
          <div class="seek-knob" id="seek-knob"></div>
        </div>
        <span class="seek-time" id="seek-total">${fmt(t.duration)}</span>
      </div>`;
  },

  volumeControls(state) {
    return `
      <div class="pb-right">
        <button class="icon-btn like-btn ${state.liked ? "is-on" : ""}" data-act="like" title="Love this track">${icon("heart", 16)}</button>
        <button class="icon-btn" data-act="vol-down" title="Volume down">${icon("minus", 14)}</button>
        <div class="vol-track" id="vol-track" role="slider" aria-label="Volume" aria-valuemin="0" aria-valuemax="100" tabindex="0">
          <div class="vol-fill" id="vol-fill"></div>
        </div>
        <button class="icon-btn" data-act="vol-up" title="Volume up">${icon("plus", 14)}</button>
      </div>`;
  }
};
