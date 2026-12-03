/* Widget layer — every widget in the mockup as a render function.
   Each takes the app state and returns an HTML string. */

const ICONS = {
  search: '<circle cx="11" cy="11" r="7"/><path d="M21 21l-4.35-4.35"/>',
  sliders: '<path d="M4 7h9M17 7h3M4 12h3M11 12h9M4 17h9M17 17h3"/><circle cx="15" cy="7" r="2"/><circle cx="9" cy="12" r="2"/><circle cx="15" cy="17" r="2"/>',
  settings: '<circle cx="12" cy="12" r="3"/><path d="M12 3v2.5M12 18.5V21M3 12h2.5M18.5 12H21M5.6 5.6l1.8 1.8M16.6 16.6l1.8 1.8M18.4 5.6l-1.8 1.8M7.4 16.6l-1.8 1.8"/>',
  note: '<path d="M9 18V5l10-2v13"/><circle cx="6.5" cy="18" r="2.5"/><circle cx="16.5" cy="16" r="2.5"/>',
  "chevron-down": '<path d="M6 9l6 6 6-6"/>',
  "chevron-right": '<path d="M9 6l6 6-6 6"/>',
  stop: '<rect x="6" y="6" width="12" height="12" rx="1.5"/>',
  play: '<path d="M8 5.5 19 12 8 18.5z"/>',
  pause: '<rect x="7.5" y="5" width="3.6" height="14" rx="1.1"/><rect x="12.9" y="5" width="3.6" height="14" rx="1.1"/>',
  prev: '<path d="M19 5.5v13L9 12z"/><rect x="4.5" y="5.5" width="2" height="13" rx="1"/>',
  next: '<path d="M5 5.5v13L15 12z"/><rect x="17.5" y="5.5" width="2" height="13" rx="1"/>',
  heart: '<path d="M20.8 4.6a5.5 5.5 0 0 0-7.8 0L12 5.7l-1-1.1a5.5 5.5 0 0 0-7.8 7.8L12 21l8.8-8.6a5.5 5.5 0 0 0 0-7.8z"/>',
  playlist: '<path d="M4 6h12M4 10h12M4 14h7"/><path d="M16 11l4 2.5-4 2.5z"/>',
  shuffle: '<path d="M16 4h4v4M4 20 20 4M20 16v4h-4M15 15l5 5M4 4l5 5"/>',
  volume: '<path d="M4 9v6h4l5 4V5L8 9z"/><path d="M16.5 8.5a5 5 0 0 1 0 7"/>'
};

const FILLED = new Set(["play", "pause", "prev", "next", "stop"]);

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

function coverStyle(cover) {
  return `background:linear-gradient(140deg, ${cover[0]}, ${cover[1]})`;
}

function coverVars(cover) {
  return `style="--cover-a:${cover[0]};--cover-b:${cover[1]}"`;
}

/* fooyin's %duration% / Utils::msToString: [HH:]mm:ss. */
function fmt(seconds) {
  const total = Math.max(0, Math.floor(seconds));
  const hours = Math.floor(total / 3600);
  const mins = Math.floor((total % 3600) / 60);
  const secs = total % 60;
  const body = `${String(mins).padStart(2, "0")}:${String(secs).padStart(2, "0")}`;
  return hours ? `${String(hours).padStart(2, "0")}:${body}` : body;
}

/* Which lyric line the playback position falls on. */
function activeLyric(position, duration) {
  const progress = duration > 0 ? Math.max(0, Math.min(1, position / duration)) : 0;
  return Math.min(LYRICS.length - 1, Math.floor(progress * LYRICS.length));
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
  /* ----------------------------------------------------------- title bar */
  titleBar() {
    const menus = ["File", "Edit", "View", "Layout", "Playback", "Library", "Help"];
    return `
      <div class="brand">
        <span class="brand-mark">${icon("note", 16)}</span>
        <span class="brand-name">fooyin</span>
      </div>
      <nav class="menus" aria-label="Menu bar">
        ${menus.map((m) => `<button class="menu-item" type="button">${m}</button>`).join("")}
      </nav>
      <div class="title-actions">
        <button class="tb-btn" type="button" title="Search">${icon("search", 16)}</button>
        <button class="tb-btn" type="button" title="Layout editing">${icon("sliders", 16)}</button>
        <button class="tb-btn" type="button" title="Preferences">${icon("settings", 16)}</button>
      </div>`;
  },

  /* ------------------------------------------------------------- sidebar */
  sidebar(state) {
    return `
      <div class="sidebar-heading">LIBRARY</div>
      <div class="tree">${W.treeRows(state)}</div>`;
  },

  treeRows(state) {
    const summary = LIBRARY.find((node) => node.kind === "summary");
    const open = state.summaryExpanded !== false;
    const summaryRow = `
      <div class="tree-row is-summary" data-act="tree-summary">
        <span class="tree-chev">${icon(open ? "chevron-down" : "chevron-right", 12)}</span>
        <span class="tree-text">
          <span class="tree-label">${esc(summary.label)}</span>
          <span class="tree-count">${esc(summary.count)}</span>
        </span>
      </div>`;

    if (!open) return summaryRow;

    return summaryRow + LIBRARY.filter((node) => node.kind !== "summary").map((node) => {
      const expanded = state.expanded[node.label] ?? node.expanded;
      const artistRow = `
        <div class="tree-row indent-1" data-act="tree-artist" data-artist="${esc(node.label)}">
          <span class="tree-chev">${icon(expanded ? "chevron-down" : "chevron-right", 12)}</span>
          <span class="tree-text"><span class="tree-label">${esc(node.label)}</span></span>
        </div>`;

      if (!expanded || !node.albums) return artistRow;

      return artistRow + node.albums.map((album) => `
        <div class="tree-row has-cover indent-2 ${state.libAlbum === album.label ? "is-selected" : ""}"
             data-act="tree-album" data-album="${esc(album.label)}">
          <span class="tree-cover" style="${coverStyle(album.cover)}"></span>
          <span class="tree-text">
            <span class="tree-label">${esc(album.label)}</span>
            <span class="tree-count">${esc(album.count)}</span>
          </span>
        </div>`).join("");
    }).join("");
  },

  /* ------------------------------------------------------------ playlist */
  playlist(state) {
    return `
      <label class="field pl-search">
        ${icon("search", 15)}
        <input id="pl-search" type="search" placeholder="Search library…" value="${esc(state.query)}" autocomplete="off" spellcheck="false">
      </label>
      <div class="pl-table">
        <div class="pl-head">
          <span class="c">Playing</span>
          <span>Artist/Album</span>
          <span class="r">Track</span>
          <span>Title</span>
          <span class="r">Duration</span>
        </div>
        <div class="pl-body" id="pl-rows">${W.trackRows(state)}</div>
      </div>`;
  },

  trackRows(state) {
    const list = filteredTracks(state);
    if (!list.length) {
      return `<div class="pl-empty">No tracks match “${esc(state.query.trim())}”</div>`;
    }

    return list.map(({ track, i }) => {
      const isPlaying = i === state.index;
      const isSelected = i === state.selected;
      const cls = ["pl-row", isPlaying ? "is-playing" : "", isSelected ? "is-selected" : ""]
        .filter(Boolean).join(" ");

      return `
        <div class="${cls}" data-act="track" data-i="${i}" tabindex="0">
          <span class="pl-playing">${isPlaying && state.playing ? '<span class="eq"><i></i><i></i><i></i></span>' : ""}</span>
          <span class="pl-artistalbum">${esc(track.albumArtist)} - ${esc(track.album)}</span>
          <span class="pl-track">${String(track.track).padStart(2, "0")}</span>
          <span class="pl-title">${esc(track.title)}</span>
          <span class="pl-duration">${fmt(track.duration)}</span>
        </div>`;
    }).join("");
  },

  /* --------------------------------------------------------------- lyrics */
  lyrics(state) {
    const track = TRACKS[state.index];
    const active = activeLyric(state.position, track.duration);

    return `
      <div class="lyrics-wrap" id="lyr-list" data-active="${active}">
        ${LYRICS.map((line, i) => `
          <div class="lyr-line ${i === active ? "is-active" : i < active ? "is-past" : ""}">${esc(line)}</div>`).join("")}
      </div>`;
  },

  /* ---------------------------------------------------------- now playing */
  rail(state) {
    const track = TRACKS[state.index];

    const row = (label, value) => `
      <div class="np-row">
        <span class="np-key">${esc(label)}</span>
        <span class="np-val">${esc(value)}</span>
      </div>`;

    return `
      <article class="now-playing">
        <div class="np-cover" ${coverVars(track.cover)}></div>
        <h1 class="np-title">${esc(track.title)}</h1>
        <p class="np-subtitle">${esc(track.artist)} · ${esc(track.album)}</p>
        <hr class="np-sep">
        <div class="np-sections">
          <section class="np-section">
            <h2 class="np-heading">METADATA</h2>
            ${row("Album Artist", track.albumArtist)}
            ${row("Date", track.year)}
            ${row("Genre", track.genre)}
            ${row("Track Number", track.track)}
          </section>
          <section class="np-section">
            <h2 class="np-heading">LOCATION</h2>
            ${row("File Name", track.fileName)}
            ${row("Folder", track.folder)}
            ${row("File Path", track.filePath)}
            ${row("File Size", track.fileSize)}
            ${row("Last Modified", track.lastModified)}
            ${row("Created", track.created)}
            ${row("Added", track.added)}
          </section>
          <section class="np-section">
            <h2 class="np-heading">GENERAL</h2>
            ${row("Duration", fmt(track.duration))}
            ${row("Samples", Math.round(track.duration * track.sampleRate).toLocaleString("en-US"))}
            ${row("Channels", track.channels ?? 2)}
            ${row("Bit Depth", track.bitDepth)}
            ${row("Bitrate", `${track.bitrate} kbps`)}
            ${row("Sample Rate", `${track.sampleRate} Hz`)}
            ${row("Codec", track.codec)}
          </section>
        </div>
      </article>`;
  },

  /* ------------------------------------------------------------- transport */
  transport(state) {
    const track = TRACKS[state.index];

    return `
      <div class="tp-left">
        <button class="tp-btn" type="button" data-act="stop" title="Stop">${icon("stop", 12)}</button>
        <button class="tp-btn" type="button" data-act="prev" title="Previous">${icon("prev", 16)}</button>
        <button class="tp-btn tp-play" type="button" data-act="playpause" title="${state.playing ? "Pause" : "Play"}" aria-label="${state.playing ? "Pause" : "Play"}">${icon(state.playing ? "pause" : "play", 18)}</button>
        <button class="tp-btn" type="button" data-act="next" title="Next">${icon("next", 16)}</button>
      </div>
      <div class="seekbar">
        <span class="time" id="seek-cur">${fmt(state.position)}</span>
        <div class="seek-track" id="seek-track" role="slider" aria-label="Seek" aria-valuemin="0" aria-valuemax="${track.duration}" aria-valuenow="${Math.round(state.position)}" aria-valuetext="${fmt(state.position)} of ${fmt(track.duration)}" tabindex="0">
          <div class="seek-fill" id="seek-fill"></div>
          <div class="seek-knob" id="seek-knob"></div>
        </div>
        <span class="time" id="seek-total">${fmt(track.duration)}</span>
      </div>
      <div class="tp-right">
        <button class="tp-btn like-btn ${state.liked ? "is-on" : ""}" type="button" data-act="like" title="Love this track" aria-pressed="${state.liked}">${icon("heart", 16)}</button>
        <button class="tp-btn" type="button" title="Playlist controls" aria-disabled="true" tabindex="-1">${icon("playlist", 16)}</button>
        <button class="tp-btn ${state.shuffle ? "is-on" : ""}" type="button" data-act="shuffle" title="Shuffle" aria-pressed="${state.shuffle}">${icon("shuffle", 16)}</button>
        <div class="volume">
          <div class="vol-track" id="vol-track" role="slider" aria-label="Volume" aria-valuemin="0" aria-valuemax="100" aria-valuenow="${state.volume}" aria-valuetext="${state.volume}%" tabindex="0">
            <div class="vol-fill" id="vol-fill"></div>
            <div class="vol-knob" id="vol-knob"></div>
          </div>
          <span class="vol-icon" title="Volume">${icon("volume", 16)}</span>
        </div>
      </div>`;
  }
};
