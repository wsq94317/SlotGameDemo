# RETRO QUEST — a browser slot machine on a real probability model

A self-contained, single-file **HTML / CSS / JavaScript** slot-machine demo, built the way a real slot game is: **from a verified probability model outward**, not from the graphics in. No frameworks, no build step, no dependencies — open `index.html` and play. Every sound is synthesized at runtime with the **Web Audio API**; the graphics are pixel-art placeholders.

> A hobby project exploring how slot-machine *math* shapes a player's *emotional* experience — the odds, the near-misses and the bonus chase are all driven by a tuned, verified model rather than random animation.

## ▶️ Play it

- **Local:** open `index.html` in any modern browser — that's it. (Or serve it: `python -m http.server` then visit `http://localhost:8000`.)
- **Designer tool:** open [`tuner.html`](tuner.html) — an interactive RTP balancing tool (see [RTP Tuner](#rtp-tuner-interactive) below).
- **Live:** enable GitHub Pages (repo **Settings → Pages →** deploy from `main`, root) and open the published URL.

## What it is

An 8-bit, treasure-themed slot: **3 reels × 22 stops, a single centre payline, one fixed $1 bet.** Two chases run at once —

1. **The line game** — spin-to-spin 3-of-a-kind wins (the heartbeat).
2. **The quest meter** — a persistent bar that fills with ⭐ collected across spins toward a **Treasure Wheels** bonus (a multiplying double-wheel where the dream prize lives).

Even a losing spin usually advances *one* of the two chases, so the player is rarely left with nothing.

## The math is real — that's the point

Nothing here is a random light show. Every payout is driven by a model tuned to a target **RTP ≈ 90%**:

| Metric | Value |
|---|---|
| Reels / stops / paylines | 3 × 22 / single centre line |
| Base-game RTP | ~63.5% |
| Bonus RTP | ~26.4% |
| **Total RTP** | **≈ 89.9%** (target 90%) |
| Line hit frequency | ~8.9% (≈ 1 win in 11 spins) |
| Bonus trigger | collection meter — ≈ 1 per 120 spins |
| Max win | **1000× the bet** |

The model was verified two independent ways: **exact enumeration of all 22³ = 10,648 paylines**, and a **1,000,000-spin Monte-Carlo** simulation (both land at ≈ 90%). It follows honest, compliance-minded principles: **independent RNG per spin, fixed reel strips, and near-misses that are real symbol positions** — nothing is faked after the spin resolves.

## The C++ math engine

The numbers above come from [`math/slot_math.cpp`](math/slot_math.cpp) — a single-file, dependency-free **C++17** program that computes the full game math:

1. **Base game by exact enumeration** of all 22³ = 10,648 payline outcomes → RTP, hit frequency, EV per spin, and the full win distribution (per-symbol probability and RTP contribution).
2. **Near-miss rates** by enumeration — including the engineered Crown-Crown-watch-reel-3 case (~4× the symmetric baseline).
3. **Bonus analytically** — E[bonus] = E[A]·E[B] for the independent double-wheel, P(GRAND), and bonus RTP via renewal-reward on the collection meter (expected stars per spin → expected spins to fill).
4. **Full-session Monte-Carlo** (line wins + star collection + bonus triggers) at 1,000 and 1,000,000 spins → realized total RTP, bonus frequency, longest dry spell.

Build & run:

```
g++ -O2 -std=c++17 math/slot_math.cpp -o slot_math && ./slot_math   # or MSVC:
cl /EHsc /O2 /std:c++17 /nologo math\slot_math.cpp
```

## RTP Tuner (interactive)

[`tuner.html`](tuner.html) is a small design tool for balancing the game. It makes one idea tangible: **RTP is a budget** — `RTP = Σ (probability × payout)`, where the probabilities are fixed by the reel strips and the payouts are what you allocate.

- **Lock 🔒 the Total RTP**, then drag any payout — the *unlocked* payouts automatically rebalance so the RTP stays pinned. Lock the rows you want to protect.
- **Drag the Total RTP** itself to re-target (say, to 95%) and watch the unlocked payouts scale to meet it.
- Live readouts for each symbol's RTP contribution, base RTP, **hit frequency** (fixed by the reels, *not* the payouts), and a **volatility index** — so you can *see* the conservation law: at a fixed RTP, bigger top prizes force smaller / rarer wins elsewhere.

It runs on the game's real combination counts (22³ = 10,648 paylines), so every configuration it shows is legitimate.

## Design highlights

- **Collection-meter bonus** — ⭐ drop even on losing spins, so progress toward the bonus is always visible (a *goal-gradient* chase that carries the player across dry streaks).
- **Engineered near-miss, honestly** — the top symbol is weighted 2 / 2 / 1 across the reels, so the gut-tightening "so close" moment happens ~4× more often than an actual top win — using only real, pre-decided symbol positions.
- **Tiered feedback** — both the win **sound** and the win **visuals** escalate across four tiers with payout size, so you *hear and see* how big a win is before you read the number.
- **Anticipation riser** on the still-spinning third reel, tiered near-miss cues, coin-rain on the jackpot, and screen shake reserved for big wins.
- **Cold→hot background** and a 3-stage scene label (FOREST → … → BOSS) track meter progress.
- **WILD** (a lucky coin) flips into the symbol it completes, so wild-assisted wins read instantly.

## Tech

- **Vanilla HTML / CSS / JS** in a single file — no framework, no bundler, no dependencies.
- **C++17 math engine** (`math/slot_math.cpp`) — exact enumeration + analytic bonus EV + Monte-Carlo verification.
- **Web Audio API** for all sound (oscillators, envelopes, a limiter bus) — synthesized in the browser.
- Pure **CSS transforms** for the curved-reel perspective, reel spin/stop, and win animations.

## Notes

- **Graphics** are **AI-generated pixel-art placeholders**.
- **Audio** in this build is fully **synthesized** at runtime (no external audio files), so the project is completely self-contained.

## License

MIT — see [LICENSE](LICENSE).
