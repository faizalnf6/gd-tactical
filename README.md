# Remote Code Review GD-Tactical Chess Bot

<img src="https://i.ibb.co.com/HpqpW3cb/44afc30a-4a63-40ed-9dac-efce2b9b35e4.webp" alt="44afc30a 4a63 40ed 9dac efce2b9b35e4" border="0">

nb : untested run code.

This is a re-upload of my old chess engine, modified from the original Kojiro Chess Engine.

## Grob and Deal Lab Objective

- Integrate the engine into modern AI for a better game experience.
- Publicize the `finnstrom3693` chess PGN dataset for public support, focused on best pawn-storm type players.
- Evaluate engine performance against other engines, then optimize it or build a newer one for distinct chess player needs.
    - Example: Create a profile of a chess user, categorize their style, and find a better chess engine for them, then test it against my self-developed chess engine bot.

## Planned Changes

| Item | Before | After |
| --- | --- | --- |
| **Bot Name** | Kojiro Finn | **GD-Tactical** |
| **Playing Style** | Aggressive | **Leading** |

**Leading Style means:** Proactive, controls the center, leads the pawn storm, and forces the opponent to react, not just attacking randomly.

## Features (Planned)

- **Profile-based Engine:** Different engine behavior for different player types
- **Pawn Storm Specialist:** Optimized for Finnstrom-style play
- **Remote Code Review:** Clean, documented, and open for review
- **Performance Benchmark:** Tested against other engines

## Installation & Usage

```bash
git clone https://github.com/your-username/gd-tactical-chess-bot.git
cd gd-tactical-chess-bot
cmake -S .. -B mingw -G "MinGW Makefiles"
mingw32-make -C mingw
```

## License

This source code licensed under MIT License.

permissive copyright for modify,use,change under resposibility on good code of conduct and not violate any law.

commercial use is granted with ease and permissive right. proper attribution may included for better legal right.
