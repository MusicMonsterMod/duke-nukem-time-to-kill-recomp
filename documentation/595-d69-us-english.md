# D69 - US English spelling sweep

Job: [D69](../jobs/project.md#d69---us-english-spelling-sweep). Wording only:
no behavior, identifier, key or command changed.

## Result

- Title repository: 3133 words in 444 tracked files (documentation, job
  board and job files, manual, README, AGENTS and skill text, code comments,
  test names and messages, tool output and asset notes).
- Framework: 83 lines in `recomp/psxrecomp`, only lines the accepted patch
  adds (comments, GLSL comments inside shader strings, one log line). Upstream
  lines were left as they are, so the patch grew no new hunks. The exported
  patch applied to a clean pinned checkout reproduces all 105 working-tree
  files; against the previous patch the only differences are those 83 lines,
  each a spelling change.
- Every changed line was checked to differ from the old one by spelling alone
  (the token-for-token converter re-applied to the old line gives the new
  one). Lines that also carry a kept identifier are the only partial ones.
- Markdown heading anchors: links into renamed headings were converted with
  their headings. All link fragments in the repository were checked before and
  after: the same 16 already broken links (unrelated), none new.

## Player-facing text that changed

Menus: none. The only British menu word (COLOURED, GAMEPLAY > SCREEN FLASHES)
was already rewritten by D19AE (COLOR). No menu row changed in this job.

| Where | Before | Now |
|---|---|---|
| console `level` / goto reply (`goto.inc`, `level_select.cpp`) | Travelling to 3 ... | Traveling to 3 ... |
| console `level`, `endlevel` refusal (`level_select.cpp`) | unrecognised game code | unrecognized game code |
| console `light` usage (`dynamic_lights.inc`) | (colour 0-4 ...), (colour 0-32 ...) | (color 0-4 ...), (color 0-32 ...) |
| console `lamp` help (`level_lights.inc`) | its colour (also colour) | its color (also colour) - the alias keeps its name |
| `run.py` cancel | Settings cancelled; no selection saved. | Settings canceled; ... |
| `run.py` / `player_profiles.py` help and summary | coloured flashes, dynamite behaviour | colored flashes, dynamite behavior |
| stderr diagnostics (`[TTK damage]`, `[TTK prop light]`, replay normalize refusal, `psxrecomp: screen-color model`) | armour, colour, normalise, screen-colour | armor, color, normalize, screen-color |
| tool messages (icon, font and look builders) | colour(s) | color(s) |

`tools/local/performance_audit.py` accepts both `Traveling to` and the old
`Travelling to`, so earlier captures still parse. The console syntax test's
color mask for the reply is one character shorter (`Traveling`).

Checked live (offscreen, private profile and fresh cards, debug port): `level
3` replied `Traveling to 3 GOLD AND GUNS...` and arrived in level 3; `light 9 9
9` showed the new usage line; `lamp` help shows `its color (also colour)`.

## Kept as they are

Rename candidates (not renamed; each needs its own agreed migration):

- Environment variables `DNTTK_JEWEL_COLOURS`, `DNTTK_KEYCARD_COLOURS`,
  `DNTTK_NORMALISE_EQUIV`, and the value `DNTTK_AIM_CROSSHAIR_ENEMY=centre`.
- Console verbs: `lamp colour` stays an alias of `lamp color` (both work; the
  help names it).
- File names: `recomp/src/ttk/jewel_colours.inc`, `keycard_colours.inc`,
  `documentation/318-d20h-colour-restore.md`,
  `500-d08a46-coloured-keycards.md`, `501-d08a45-family-jewel-colours.md`
  (renaming breaks links and history).
- Data keys: `colour_of` in `assets/ui/items/items.json`, `colour` in the
  generated digit provenance JSON (`build_ttk_inv_digits.py`).
- Code identifiers: for example `KeycardRecolour`, `JewelRecolour`,
  `say_recoloured`, `cage_colour`, `lamp_colour`, `snap_centre`, the menu text
  flag `centre`, `armour` locals, `analyse()` in two tools. No saved profile
  key uses a British spelling.

Content that records history or other people's words:

- D19AE's Before column (note 594: STICK CENTRE DEADZONE, COLOURED FULL
  SCREEN FLASHES) and the D69 intake naming COLOURED as the reported word.
- Captured console replies in `documentation/reports/*.json`.
- Quoted outside sources and names: Theatrecrafts and the LSi quotation in
  note 541; URLs.
- `recomp/patches/history/` (applied patch history) and disc text.

## Word list

British spelling, US spelling, occurrences, files (title repository).

| British | US | Count | Files |
|---|---|---|---|
| colour | color | 794 | 177 |
| centre | center | 349 | 124 |
| colours | colors | 332 | 114 |
| cancelled | canceled | 290 | 57 |
| behaviour | behavior | 255 | 100 |
| armour | armor | 120 | 27 |
| grey | gray | 119 | 42 |
| coloured | colored | 93 | 40 |
| centred | centered | 84 | 52 |
| normalise | normalize | 44 | 15 |
| neighbouring | neighboring | 40 | 31 |
| greyed | grayed | 39 | 12 |
| neighbours | neighbors | 33 | 25 |
| judgement | judgment | 30 | 17 |
| labelled | labeled | 28 | 21 |
| greys | grays | 24 | 16 |
| neighbour | neighbor | 22 | 17 |
| catalogue | catalog | 20 | 7 |
| recognised | recognized | 19 | 15 |
| artefacts | artifacts | 18 | 10 |
| licence | license | 17 | 11 |
| recoloured | recolored | 17 | 12 |
| cancelling | canceling | 16 | 8 |
| centres | centers | 14 | 12 |
| maximised | maximized | 14 | 8 |
| normalised | normalized | 14 | 11 |
| maths | math | 13 | 9 |
| modelled | modeled | 13 | 11 |
| travelling | traveling | 12 | 8 |
| analogue | analog | 11 | 11 |
| vapour | vapor | 11 | 6 |
| synchronised | synchronized | 10 | 5 |
| panelling | paneling | 9 | 6 |
| acknowledgement | acknowledgment | 8 | 6 |
| artefact | artifact | 8 | 6 |
| honours | honors | 7 | 7 |
| programme | program | 7 | 6 |
| travelled | traveled | 7 | 7 |
| centring | centering | 6 | 6 |
| recentre | recenter | 6 | 4 |
| favour | favor | 5 | 5 |
| initialisation | initialization | 5 | 3 |
| kerb | curb | 5 | 4 |
| recognisable | recognizable | 5 | 5 |
| recognises | recognizes | 5 | 5 |
| recolour | recolor | 5 | 4 |
| recolouring | recoloring | 5 | 5 |
| storey | story | 5 | 5 |
| unrecognised | unrecognized | 5 | 3 |
| defenceless | defenseless | 4 | 2 |
| greying | graying | 4 | 3 |
| honoured | honored | 4 | 4 |
| optimise | optimize | 4 | 3 |
| unsynchronised | unsynchronized | 4 | 4 |
| analysing | analyzing | 3 | 3 |
| equalled | equaled | 3 | 3 |
| greyscale | grayscale | 3 | 3 |
| initialises | initializes | 3 | 3 |
| normalises | normalizes | 3 | 3 |
| rasterises | rasterizes | 3 | 3 |
| recolours | recolors | 3 | 3 |
| analysed | analyzed | 2 | 1 |
| behavioural | behavioral | 2 | 1 |
| capitalised | capitalized | 2 | 2 |
| catalogued | cataloged | 2 | 2 |
| catalogues | catalogs | 2 | 2 |
| colouring | coloring | 2 | 2 |
| honour | honor | 2 | 2 |
| levelling | leveling | 2 | 2 |
| maximise | maximize | 2 | 1 |
| optimisation | optimization | 2 | 2 |
| panelled | paneled | 2 | 2 |
| quantisation | quantization | 2 | 2 |
| quantised | quantized | 2 | 2 |
| recognise | recognize | 2 | 2 |
| summarised | summarized | 2 | 2 |
| summarises | summarizes | 2 | 2 |
| synchronisation | synchronization | 2 | 2 |
| utilisation | utilization | 2 | 2 |
| analogues | analogs | 1 | 1 |
| analyser | analyzer | 1 | 1 |
| analysers | analyzers | 1 | 1 |
| anticlockwise | counterclockwise | 1 | 1 |
| criticised | criticized | 1 | 1 |
| initialised | initialized | 1 | 1 |
| initialisers | initializers | 1 | 1 |
| initialising | initializing | 1 | 1 |
| labelling | labeling | 1 | 1 |
| levelled | leveled | 1 | 1 |
| licences | licenses | 1 | 1 |
| manoeuvre | maneuver | 1 | 1 |
| maximises | maximizes | 1 | 1 |
| metre | meter | 1 | 1 |
| metres | meters | 1 | 1 |
| minimise | minimize | 1 | 1 |
| modernised | modernized | 1 | 1 |
| offence | offense | 1 | 1 |
| optimised | optimized | 1 | 1 |
| optimising | optimizing | 1 | 1 |
| organise | organize | 1 | 1 |
| orthonormalise | orthonormalize | 1 | 1 |
| orthonormalised | orthonormalized | 1 | 1 |
| quantise | quantize | 1 | 1 |
| rasterise | rasterize | 1 | 1 |
| rasterised | rasterized | 1 | 1 |
| recentred | recentered | 1 | 1 |
| relabelled | relabeled | 1 | 1 |
| remodelling | remodeling | 1 | 1 |
| renormalisation | renormalization | 1 | 1 |
| resynchronise | resynchronize | 1 | 1 |
| serialise | serialize | 1 | 1 |
| signalling | signaling | 1 | 1 |
| stabilisation | stabilization | 1 | 1 |
| theatre | theater | 1 | 1 |
| uninitialised | uninitialized | 1 | 1 |
| unlabelled | unlabeled | 1 | 1 |
| unrecognisable | unrecognizable | 1 | 1 |

## Guard

`scripts/ci/check_spelling.py` keeps the repository in US English. It reads
every tracked text file: Markdown and text prose (not fenced blocks, code
spans, URLs, link targets or paths), comments and string literals in C/C++,
Python, TOML, YAML, shell, CMake and JSON, and only the added lines of the
framework patch. Tokens with an underscore, a digit or camelCase are
identifiers and pass. The word list is explicit (no blanket `-ise` rule), so
advertise, surprise, cancellation and analyses pass.

`scripts/ci/check_repo.py` runs it, so the CI hygiene job and the local
pre-commit check fail on a new British spelling, printing the file, line and
US form. Real exceptions (the names kept above, quotations, history) go in
`scripts/ci/spelling-allow.txt`: a whole file, `path :: line substring`, or
`word: Name`. `recomp/tests/local/test_us_spelling.py` covers the word forms,
each context, the allowlist and the whole-repository pass. The rule is in
AGENTS.md, the continue skill and `.cursor/rules/writing.mdc`.
