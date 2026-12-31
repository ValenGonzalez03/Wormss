# Repository instructions

## C++ validation hooks

For tasks that change C++ source or header files, run the project hooks from
the repository root before finishing:

- `./run-hooks.sh all <narrowest directory containing changed files>` runs all
  hooks in order: `clang-format`, `cpplint`, then `cppcheck`.
- Individual hooks remain available: `fmt` (`clang-format`), `lint`
  (`cpplint`), and `check` (`cppcheck`). `cpplint` and `cppcheck` accept a
  changed C++ file or narrow directory.

`all` and `clang-format` require a directory. The clang-format hook formats C++
files recursively through `clang-format-all`; use the narrowest practical
directory and review the diff for unrelated formatting changes. Preserve
pre-existing user changes, fix reported issues, and rerun the relevant hooks.

## Running the game

- Use `./run-game.sh` from the repository root to launch one server and the
  requested number of local clients; it automates the lobby prompts and starts
  the match. The script expects executable `build/server` and `build/client`
  binaries and `stdbuf`; build the project first if they are missing.
- Defaults are 2 players, scenario 3, and server port 9000. Options:
  `-p N` players, `-w N` scenario, `-P N` port, `-b DIR` binary directory,
  `-d` enable `DEBUG=true` in clients, and `-t` open log views in
  `gnome-terminal`.
- The script clears `logs/server.log` and `logs/client_*.log` before launching.
  Preserve or copy any logs needed before running it. It cleans up the
  processes it started when interrupted (Ctrl+C) or when it exits.
- Ensure the selected port is free before launch. The logs are written under
  `logs/`; use `-t` for terminal views or `tail -f logs/*.log` to inspect them.

## Project architecture and integration notes

- The CMake project builds three executables: `client`, `server`, and `editor`.
  The server owns authoritative game rules, turns, and Box2D simulation; the
  client renders snapshots and sends player commands.
- `GameState` is the shared server-to-client snapshot in
  `src/common/game_state.h`. If changing its wire data, update both its
  serialization and deserialization in the same field order, and check its
  producers/consumers. The current snapshot includes player team colors,
  per-worm jump and landing phases, and turn/post-attack-grace timers.
- Keep client rendering responsibilities separated: `WorldView` and `Worm`
  handle world entities and world-positioned elements; `InterfaceView` handles
  screen-space HUD. `Client::make_interface_state` prepares HUD data from a
  `GameState`.
- Team colors are assigned by the server and sent with each game state. Team
  health-bar ratios are currently derived client-side from a cached initial
  health baseline and the worms in each snapshot.
- Treat `docs/analisis_proyecto_worms.md` as a code-informed reference, not as
  an authority over the source. Re-check findings before acting on them. One
  currently confirmed caution, if touching that code: `WorldView::update`
  erases entries from `explodables` while range-iterating the same map.
