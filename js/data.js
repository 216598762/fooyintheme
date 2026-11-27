/* Sample content for the coded layout. Track metadata is invented;
   covers are rendered as gradients built from the base16 palette. */

const TRACKS = [
  { title: "Midnight City", artist: "M83", album: "Hurry Up, We're Dreaming", duration: 243, year: 2011, genre: "Synth-pop", format: "FLAC", depth: "24-bit", rate: "96 kHz", plays: 128, added: "12 Mar 2026", cover: ["#6A9FB5", "#AA759F"] },
  { title: "The Less I Know the Better", artist: "Tame Impala", album: "Currents", duration: 216, year: 2015, genre: "Psychedelic Pop", format: "FLAC", depth: "16-bit", rate: "44.1 kHz", plays: 96, added: "04 Feb 2026", cover: ["#D28445", "#8F5536"] },
  { title: "Instant Crush", artist: "Daft Punk", album: "Random Access Memories", duration: 337, year: 2013, genre: "Electronic", format: "FLAC", depth: "24-bit", rate: "88.2 kHz", plays: 212, added: "12 Mar 2026", cover: ["#F4BF75", "#6A9FB5"] },
  { title: "Everything In Its Right Place", artist: "Radiohead", album: "Kid A", duration: 251, year: 2000, genre: "Art Rock", format: "ALAC", depth: "16-bit", rate: "44.1 kHz", plays: 64, added: "28 Jan 2026", cover: ["#75B5AA", "#6A9FB5"] },
  { title: "Nights", artist: "Frank Ocean", album: "Blonde", duration: 307, year: 2016, genre: "R&B", format: "FLAC", depth: "24-bit", rate: "48 kHz", plays: 151, added: "19 Feb 2026", cover: ["#AA759F", "#AC4142"] },
  { title: "Teardrop", artist: "Massive Attack", album: "Mezzanine", duration: 329, year: 1998, genre: "Trip Hop", format: "FLAC", depth: "16-bit", rate: "44.1 kHz", plays: 88, added: "02 Jan 2026", cover: ["#90A959", "#505050"] },
  { title: "Smalltown Boy", artist: "Bronski Beat", album: "The Age of Consent", duration: 303, year: 1984, genre: "Synth-pop", format: "FLAC", depth: "16-bit", rate: "44.1 kHz", plays: 41, added: "11 Nov 2025", cover: ["#AC4142", "#D28445"] },
  { title: "Windowlicker", artist: "Aphex Twin", album: "Windowlicker", duration: 366, year: 1999, genre: "IDM", format: "FLAC", depth: "24-bit", rate: "44.1 kHz", plays: 73, added: "07 Dec 2025", cover: ["#6A9FB5", "#90A959"] },
  { title: "Kerala", artist: "Bonobo", album: "Migration", duration: 237, year: 2017, genre: "Downtempo", format: "FLAC", depth: "24-bit", rate: "48 kHz", plays: 120, added: "23 Apr 2026", cover: ["#75B5AA", "#303030"] },
  { title: "Motion Picture Soundtrack", artist: "Radiohead", album: "Kid A", duration: 200, year: 2000, genre: "Art Rock", format: "ALAC", depth: "16-bit", rate: "44.1 kHz", plays: 39, added: "28 Jan 2026", cover: ["#75B5AA", "#6A9FB5"] },
  { title: "Genesis", artist: "Grimes", album: "Visions", duration: 255, year: 2012, genre: "Dream Pop", format: "FLAC", depth: "16-bit", rate: "44.1 kHz", plays: 57, added: "15 May 2026", cover: ["#AA759F", "#F4BF75"] },
  { title: "Roygbiv", artist: "Boards of Canada", album: "Music Has the Right to Children", duration: 151, year: 1998, genre: "Ambient", format: "FLAC", depth: "24-bit", rate: "44.1 kHz", plays: 102, added: "30 May 2026", cover: ["#F4BF75", "#90A959"] }
];

const LIBRARY_NODES = [
  ["artists", "Artists", 214],
  ["albums", "Albums", 396],
  ["genres", "Genres", 42],
  ["recent", "Recently Added", 38]
];

/* Public-domain text (John Newton, 1779) — stand-in for a timed .lrc. */
const LYRICS = [
  "Amazing grace, how sweet the sound",
  "That saved a wretch like me",
  "I once was lost, but now am found",
  "Was blind, but now I see",
  "'Twas grace that taught my heart to fear",
  "And grace my fears relieved",
  "How precious did that grace appear",
  "The hour I first believed"
];
