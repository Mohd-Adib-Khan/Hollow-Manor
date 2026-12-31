# Project Context: 2D Dungeon Adventure Game (C++ / SFML)
- **OS & Compiler:** Ubuntu 26.04 LTS, g++ (C++20), CMake.
- **Library:** SFML v${SFML_VER} (`Graphics`, `Window`, `System`, `Audio`).
- **Architecture:** Fixed-timestep/delta-time game loop, 2D tile-based dungeon map (`32x32` tiles), AABB collision detection, entity state machine (`Idle`, `Walk`, `Attack`, `Hurt`).

# Strict Output & Token Rules
- Keep responses concise (under 200 words unless full file generation is requested).
- Output exact C++ code or unified diffs only; skip generic intros, summaries, and obvious boilerplate explanations.
- Never scan `build/`, `assets/`, or `.codelite/` directories unless explicitly asked.
- Only read files explicitly referenced with `@filename`.
- Always check for memory safety (RAII, smart pointers) and frame-rate-independent movement (`dt`).
