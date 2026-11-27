/* App wiring: state, rendering, and the interactions each widget needs. */

(function () {
  "use strict";

  const $ = (sel, root) => (root || document).querySelector(sel);

  const state = {
    playing: false,
    index: 0,
    selected: 0,
    position: 96,
    volume: 72,
    shuffle: false,
    repeat: 0,
    liked: false,
    query: "",
    libQuery: "",
    libNode: "all"
  };

  const current = () => TRACKS[state.index];

  let playlistSig = "";
  let treeSig = "";
  let lyricIdx = -1;

  /* ------------------------------------------------------------- render */

  function mount() {
    $("#statusbar").innerHTML = W.statusBar(state);
    $("#library").innerHTML = W.libraryTree(state);
    $("#searchbar").innerHTML = W.searchBar(state);
    $("#playlist").innerHTML = W.playlist(state);
    $("#selection").innerHTML = W.selectionInfo(state);
    $("#lyrics").innerHTML = W.lyrics(state);
    $("#artwork").innerHTML = W.artwork(state);
    $("#playerbar").innerHTML = W.playerBar(state);

    bindSliders();
    syncAll();
  }

  function syncAll() {
    renderPlaylist();
    renderTree();
    renderSelection();
    renderArtwork();
    renderNowPlaying();
    renderTransport();
    renderLyrics(true);
    renderPlayback();
    renderVolume();
  }

  function renderPlaylist() {
    const sig = JSON.stringify([state.index, state.selected, state.query]);
    if (sig === playlistSig) return;
    playlistSig = sig;
    $("#plrows").innerHTML = W.trackRows(state);
    $("#srch-meta").textContent = W.searchMeta(state);
  }

  function renderTree() {
    const sig = JSON.stringify([state.libQuery, state.libNode]);
    if (sig === treeSig) return;
    treeSig = sig;
    $("#tree").innerHTML = W.treeRows(state);
  }

  function renderSelection() {
    $("#selection").innerHTML = W.selectionInfo(state);
  }

  function renderArtwork() {
    $("#artwork").innerHTML = W.artwork(state);
  }

  function renderNowPlaying() {
    const t = current();
    $("#pb-art").style.background = grad(t.cover);
    $("#pb-title").textContent = t.title;
    $("#pb-artist").textContent = t.artist;
  }

  function renderTransport() {
    $("#btn-play").innerHTML = state.playing ? icon("pause", 18) : icon("play", 18);
    $('[data-act="shuffle"]').classList.toggle("is-on", state.shuffle);
    const repeat = $('[data-act="repeat"]');
    repeat.classList.toggle("is-on", state.repeat > 0);
    repeat.innerHTML = icon(state.repeat === 2 ? "repeat-one" : "repeat", 16);
    $('[data-act="like"]').classList.toggle("is-on", state.liked);
  }

  function renderPlayback() {
    const duration = current().duration;
    const p = Math.max(0, Math.min(1, state.position / duration));

    $("#seek-cur").textContent = fmt(state.position);
    $("#seek-total").textContent = fmt(duration);
    $("#seek-fill").style.width = (p * 100) + "%";
    $("#seek-knob").style.left = (p * 100) + "%";

    renderLyrics(false);
  }

  function renderLyrics(force) {
    if (force) {
      $("#lyrics").innerHTML = W.lyrics(state);
      lyricIdx = -1;
    }
    const list = $("#lyr-list");
    if (!list) return;

    const p = Math.max(0, Math.min(1, state.position / current().duration));
    const idx = Math.min(LYRICS.length - 1, Math.floor(p * LYRICS.length));

    if (idx === lyricIdx) return;
    lyricIdx = idx;

    list.style.transform = `translateY(${-(idx * 34 + 17)}px)`;
    Array.prototype.forEach.call(list.children, (line, i) => {
      line.classList.toggle("is-active", i === idx);
      line.classList.toggle("is-past", i < idx);
    });
  }

  function renderVolume() {
    $("#vol-fill").style.width = Math.max(0, Math.min(100, state.volume)) + "%";
  }

  /* ----------------------------------------------------------- transport */

  function play(index) {
    state.index = index;
    state.selected = index;
    state.position = 0;
    state.playing = true;
    syncAll();
  }

  function toggle() {
    state.playing = !state.playing;
    renderTransport();
  }

  function next() {
    state.index = (state.index + 1) % TRACKS.length;
    state.selected = state.index;
    state.position = 0;
    syncAll();
  }

  function prev() {
    if (state.position > 4) {
      state.position = 0;
      renderPlayback();
      return;
    }
    state.index = (state.index - 1 + TRACKS.length) % TRACKS.length;
    state.selected = state.index;
    state.position = 0;
    syncAll();
  }

  function nudgeVolume(delta) {
    state.volume = Math.max(0, Math.min(100, state.volume + delta));
    renderVolume();
  }

  /* ---------------------------------------------------------- interactions */

  document.addEventListener("click", (event) => {
    const el = event.target.closest("[data-act]");
    if (!el) return;

    switch (el.dataset.act) {
      case "track": state.selected = Number(el.dataset.i); syncAll(); break;
      case "playpause": toggle(); break;
      case "prev": prev(); break;
      case "next": next(); break;
      case "shuffle": state.shuffle = !state.shuffle; renderTransport(); break;
      case "repeat": state.repeat = (state.repeat + 1) % 3; renderTransport(); break;
      case "like": state.liked = !state.liked; renderTransport(); break;
      case "vol-down": nudgeVolume(-5); break;
      case "vol-up": nudgeVolume(5); break;
      case "node": state.libNode = el.dataset.node; renderTree(); break;
    }
  });

  document.addEventListener("dblclick", (event) => {
    const el = event.target.closest('[data-act="track"]');
    if (el) play(Number(el.dataset.i));
  });

  document.addEventListener("input", (event) => {
    if (event.target.id === "lib-search") {
      state.libQuery = event.target.value;
      renderTree();
    }
    if (event.target.id === "srch-input") {
      state.query = event.target.value;
      playlistSig = "";
      renderPlaylist();
    }
  });

  document.addEventListener("keydown", (event) => {
    if (/^(INPUT|TEXTAREA|SELECT)$/.test(event.target.tagName)) return;

    if (event.code === "Space") {
      event.preventDefault();
      toggle();
    } else if (event.key === "ArrowRight") {
      event.preventDefault();
      state.position = Math.min(current().duration, state.position + 5);
      renderPlayback();
    } else if (event.key === "ArrowLeft") {
      event.preventDefault();
      state.position = Math.max(0, state.position - 5);
      renderPlayback();
    }
  });

  function bindSliders() {
    const seek = $("#seek-track");
    const seekTo = (event) => {
      const rect = seek.getBoundingClientRect();
      const p = Math.min(1, Math.max(0, (event.clientX - rect.left) / rect.width));
      state.position = p * current().duration;
      renderPlayback();
    };
    let draggingSeek = false;
    seek.addEventListener("pointerdown", (event) => {
      draggingSeek = true;
      seek.setPointerCapture(event.pointerId);
      seekTo(event);
    });
    seek.addEventListener("pointermove", (event) => { if (draggingSeek) seekTo(event); });
    seek.addEventListener("pointerup", () => { draggingSeek = false; });
    seek.addEventListener("pointercancel", () => { draggingSeek = false; });

    const vol = $("#vol-track");
    const setVolume = (event) => {
      const rect = vol.getBoundingClientRect();
      const p = Math.min(1, Math.max(0, (event.clientX - rect.left) / rect.width));
      state.volume = Math.round(p * 100);
      renderVolume();
    };
    let draggingVol = false;
    vol.addEventListener("pointerdown", (event) => {
      draggingVol = true;
      vol.setPointerCapture(event.pointerId);
      setVolume(event);
    });
    vol.addEventListener("pointermove", (event) => { if (draggingVol) setVolume(event); });
    vol.addEventListener("pointerup", () => { draggingVol = false; });
    vol.addEventListener("pointercancel", () => { draggingVol = false; });
  }

  /* --------------------------------------------------------------- clock */

  setInterval(() => {
    if (!state.playing) return;
    state.position += 0.25;
    if (state.position >= current().duration) {
      next();
      return;
    }
    renderPlayback();
  }, 250);

  mount();
})();
