# Research 06 — Equal-cost movement range and routes

> **Created:** 2026-12-06 · **Parent:** `MASTER_PLAN.md` phase 2 · **Status:** Research recorded · **Outbound:** `plans/09_tactical_paths.md`

The current core charges one action point per orthogonal step and uses `TacticalGrid::indexOf` for stable 64-bit addresses. The browser currently tints only destinations reachable by one step. The next slice needs the cheapest route to every cell reachable within the unit's remaining budget.

A FIFO breadth-first search visits equal-cost destinations in increasing step count. Retaining each cell's predecessor gives a route back to the origin. A budget stops expansion, and blocked cells are excluded from the frontier. A heuristic search targets one endpoint, and variable terrain costs would require a cost-ordered frontier. [Red Blob Games graph search](https://www.redblobgames.com/pathfinding/a-star/introduction.html#breadth-first-search) · [Movement range guidance](https://www.redblobgames.com/x/2037-dijkstra-movement/)

`FORK:` one bounded breadth-first search for the range and its paths, versus a separate query per cell. Price of error — highlights and actual AP charge can diverge. Consulted the sources above and the existing single-step rules. Choose one range calculation, stable neighbor order and the same map obstacle list for rendering, search and commit.
