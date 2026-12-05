# Research 05 — Owner decision on selective technical reuse

> **Created:** 2026-12-06 · **Parent:** `GOAL.md` · **Status:** Owner decision recorded · **Outbound:** `HOUSE_RULES.md` R3 and `MASTER_PLAN.md`

## Owner's words

The two messages were sent on 2026-12-06 at 00:56 +03:00. Commit `16f976e` preserves their original text.

> мы толь ко опираемся на лучшие наработки из чужих проектов, мы не берем их полностью. Мы берём из них лучшие технические наработки, которые бы ным нужно было делать - но их сделали за нас

> но мы делаем свой проект

## Engineering implications

- Reconstruction offers a point of reference for native runtime investigation and specific compatibility fixes.
- The native and Android ports provide evidence for isolated adapter work, including compiler portability and input.
- Each technical adoption is verified in Krinik's own code path. [Project rule](../HOUSE_RULES.md#r3-выбирай-отдельные-технические-решения-для-нашего-проекта)
