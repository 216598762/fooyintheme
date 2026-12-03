/* App wiring: state, rendering, and the interactions each widget needs. */

(function () {
  "use strict";

  const $ = (sel, root) => (root || document).querySelector(sel);

  const state = {
    playing: true,
    index: 1,
    selected: 1,
    position: 96,
    volume: 72,
    shuffle: false,
    liked: false,
    query: "",
    libAlbum: "Currents",
    expanded: {},
    summaryExpanded: true
  };

  const current = () => TRACKS[state.index];

  /* --------------------------------------------------------------- render */

  function mount() {
    $("#titlebar").innerHTML = W.titleBar(state);
    $("#sidebar").innerHTML = W.sidebar(state);
    $("#playlist").innerHTML = W.playlist(state);
    $("#lyrics").innerHTML = W.lyrics(state);
    renderRail();
    renderTransport();
  }

  function renderSidebar() {
    $("#sidebar").innerHTML = W.sidebar(state);
  }

  function renderPlaylist() {
    const body = $("#pl-rows");
    if (body) {
      body.innerHTML = W.trackRows(state);
    }
  }

  function renderLyrics() {
    const track = current();
    const active = activeLyric(state.position, track.duration);
    const rendered = $("#lyr-list");

    if (rendered && rendered.dataset.active === String(active)) return;
    $("#lyrics").innerHTML = W.lyrics(state);
  }

  function renderRail() {
    $("#rail").innerHTML = W.rail(state);
    elideRailValues();
  }

  /* The real rail's labels elide in the middle (ClassicElidedLabel), keeping
     both the start of a path and its file name or extension visible. */
  const measurer = document.createElement("canvas").getContext("2d");

  function elideRailValues() {
    document.querySelectorAll("#rail .np-val").forEach((el) => {
      const text = el.dataset.fullText ?? el.textContent;
      el.dataset.fullText = text;

      const style = getComputedStyle(el);
      const available = el.clientWidth - 1;
      if (available <= 0) return;

      measurer.font = `${style.fontStyle} ${style.fontWeight} ${style.fontSize} ${style.fontFamily}`;
      if (measurer.measureText(text).width <= available) {
        el.textContent = text;
        el.removeAttribute("title");
        return;
      }

      let keep = 0;
      for (let i = 1; i < text.length; i += 1) {
        const left = Math.ceil(i / 2);
        const right = Math.floor(i / 2);
        const candidate = `${text.slice(0, left)}…${right ? text.slice(-right) : ""}`;
        if (measurer.measureText(candidate).width > available) break;
        keep = i;
      }

      const left = Math.ceil(keep / 2);
      const right = Math.floor(keep / 2);
      el.textContent = `${text.slice(0, left)}…${right ? text.slice(-right) : ""}`;
      el.title = text;
    });
  }

  function renderTransport() {
    $("#transport").innerHTML = W.transport(state);
    bindSliders();
    renderPlayback();
    renderVolume();
  }

  function syncTransportState() {
    const transport = $("#transport");
    if (!transport) return;

    const play = transport.querySelector('[data-act="playpause"]');
    if (play) {
      play.title = state.playing ? "Pause" : "Play";
      play.setAttribute("aria-label", state.playing ? "Pause" : "Play");
      play.innerHTML = icon(state.playing ? "pause" : "play", 18);
    }

    const like = transport.querySelector('[data-act="like"]');
    if (like) {
      like.classList.toggle("is-on", state.liked);
      like.setAttribute("aria-pressed", String(state.liked));
    }

    const shuffle = transport.querySelector('[data-act="shuffle"]');
    if (shuffle) {
      shuffle.classList.toggle("is-on", state.shuffle);
      shuffle.setAttribute("aria-pressed", String(state.shuffle));
    }
  }

  function renderPlayback() {
    const duration = current().duration;
    const p = Math.max(0, Math.min(1, state.position / duration));
    const currentTime = $("#seek-cur");
    if (!currentTime) return;

    currentTime.textContent = fmt(state.position);
    $("#seek-total").textContent = fmt(duration);
    $("#seek-fill").style.width = `${p * 100}%`;
    $("#seek-knob").style.left = `${p * 100}%`;

    const seek = $("#seek-track");
    if (seek) {
      seek.setAttribute("aria-valuenow", String(Math.round(state.position)));
      seek.setAttribute("aria-valuetext", `${fmt(state.position)} of ${fmt(duration)}`);
    }

    renderLyrics();
  }

  function renderVolume() {
    const fill = $("#vol-fill");
    if (!fill) return;
    const volume = Math.max(0, Math.min(100, state.volume));
    fill.style.width = `${volume}%`;
    $("#vol-knob").style.left = `${volume}%`;

    const slider = $("#vol-track");
    if (slider) {
      slider.setAttribute("aria-valuenow", String(volume));
      slider.setAttribute("aria-valuetext", `${volume}%`);
    }
  }

  function syncTrack() {
    state.selected = state.index;
    renderPlaylist();
    renderRail();
    renderLyrics();
    renderTransport();
  }

  function syncPlayState() {
    renderPlaylist();
    renderLyrics();
    syncTransportState();
    renderPlayback();
  }

  /* ------------------------------------------------------------- transport */

  function play(index) {
    state.index = index;
    state.selected = index;
    state.position = 0;
    state.playing = true;
    syncTrack();
  }

  function toggle() {
    state.playing = !state.playing;
    syncPlayState();
  }

  function stop() {
    state.playing = false;
    state.position = 0;
    syncPlayState();
  }

  function next() {
    state.index = (state.index + 1) % TRACKS.length;
    state.selected = state.index;
    state.position = 0;
    state.playing = true;
    syncTrack();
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
    state.playing = true;
    syncTrack();
  }

  /* --------------------------------------------------------- interactions */

  document.addEventListener("click", (event) => {
    const el = event.target.closest("[data-act]");
    if (!el) return;

    switch (el.dataset.act) {
      case "track": {
        state.selected = Number(el.dataset.i);
        for (const row of document.querySelectorAll("#pl-rows .pl-row")) {
          row.classList.toggle("is-selected", Number(row.dataset.i) === state.selected);
        }
        break;
      }
      case "playpause":
        toggle();
        break;
      case "stop":
        stop();
        break;
      case "prev":
        prev();
        break;
      case "next":
        next();
        break;
      case "shuffle":
        state.shuffle = !state.shuffle;
        syncTransportState();
        break;
      case "like":
        state.liked = !state.liked;
        syncTransportState();
        break;
      case "tree-summary":
        state.summaryExpanded = state.summaryExpanded === false;
        renderSidebar();
        break;
      case "tree-artist": {
        const artist = LIBRARY.find((node) => node.kind === "artist" && node.label === el.dataset.artist);
        if (artist) {
          const expanded = state.expanded[artist.label] ?? artist.expanded;
          state.expanded[artist.label] = !expanded;
          renderSidebar();
        }
        break;
      }
      case "tree-album":
        state.libAlbum = el.dataset.album;
        renderSidebar();
        break;
    }
  });

  document.addEventListener("dblclick", (event) => {
    const el = event.target.closest('[data-act="track"]');
    if (el) play(Number(el.dataset.i));
  });

  document.addEventListener("input", (event) => {
    if (event.target.id === "pl-search") {
      state.query = event.target.value;
      renderPlaylist();
    }
  });

  document.addEventListener("keydown", (event) => {
    if (/^(INPUT|TEXTAREA|SELECT)$/.test(event.target.tagName)) return;

    if (event.key === "Enter") {
      const row = event.target.closest('[data-act="track"]');
      if (row) {
        event.preventDefault();
        const index = Number(row.dataset.i);
        play(index);
        $(`#pl-rows .pl-row[data-i="${index}"]`)?.focus();
      }
      return;
    }

    /* Let Space activate a focused button; elsewhere it toggles playback. */
    if (event.code === "Space" && !event.target.closest("button")) {
      event.preventDefault();
      toggle();
    }
  });

  function bindTrack(track, onChange, onKey) {
    if (!track) return;

    const setValue = (event) => {
      const rect = track.getBoundingClientRect();
      const p = Math.min(1, Math.max(0, (event.clientX - rect.left) / rect.width));
      onChange(p);
    };

    let dragging = false;
    track.addEventListener("pointerdown", (event) => {
      dragging = true;
      track.setPointerCapture(event.pointerId);
      setValue(event);
    });
    track.addEventListener("pointermove", (event) => { if (dragging) setValue(event); });
    track.addEventListener("pointerup", () => { dragging = false; });
    track.addEventListener("pointercancel", () => { dragging = false; });

    if (onKey) {
      track.addEventListener("keydown", (event) => {
        if (!/^(Arrow(Left|Right|Up|Down)|Home|End)$/.test(event.key)) return;
        event.preventDefault();
        onKey(event);
      });
    }
  }

  /* Each slider owns its arrow keys, so the focused control is the one moved. */
  function bindSliders() {
    bindTrack(
      $("#seek-track"),
      (p) => {
        state.position = p * current().duration;
        renderPlayback();
      },
      (event) => {
        const duration = current().duration;
        const step = event.shiftKey ? 30 : 5;
        if (event.key === "ArrowRight" || event.key === "ArrowUp") state.position = Math.min(duration, state.position + step);
        else if (event.key === "ArrowLeft" || event.key === "ArrowDown") state.position = Math.max(0, state.position - step);
        else if (event.key === "Home") state.position = 0;
        else if (event.key === "End") state.position = duration;
        renderPlayback();
      }
    );

    bindTrack(
      $("#vol-track"),
      (p) => {
        state.volume = Math.round(p * 100);
        renderVolume();
      },
      (event) => {
        const step = event.shiftKey ? 20 : 5;
        if (event.key === "ArrowRight" || event.key === "ArrowUp") state.volume = Math.min(100, state.volume + step);
        else if (event.key === "ArrowLeft" || event.key === "ArrowDown") state.volume = Math.max(0, state.volume - step);
        else if (event.key === "Home") state.volume = 0;
        else if (event.key === "End") state.volume = 100;
        renderVolume();
      }
    );
  }

  if ("ResizeObserver" in window) {
    new ResizeObserver(elideRailValues).observe($("#rail"));
  } else {
    window.addEventListener("resize", elideRailValues);
  }

  /* ----------------------------------------------------------------- clock */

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
