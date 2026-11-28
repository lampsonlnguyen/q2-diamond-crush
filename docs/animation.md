# M5 animation

The engine emits swap, rejection, clear and fall events without changing deterministic RNG or scoring. Renderer clips falling gems to the board. Action timer excludes animation time. Animation durations (126 ms per phase) are provisional. Invalid adjacent swaps animate out and back. Input is processed after animation; hardware latency remains unverified. CI now builds the full host app and runs regression tests. Target MIPS packaging and audio remain pending.
