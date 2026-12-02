![Type-Based](Assets/images/type-based-logo.jpg)

# Type-Based

A browser typing game with falling letters, difficulty modes, dictionary packs, accounts, and player statistics.

**Stack:** JavaScript, HTML, CSS, Cloudflare Workers, D1

## Live site

The current game is the static site at [type-based-javascript.kevintieu.workers.dev](https://type-based-javascript.kevintieu.workers.dev). Accounts and stats go through the `typebased-api` Worker and the `typebased` D1 database.

## Running locally

No PHP. From this folder, start any static server:

```bash
python3 -m http.server 8000
```

Then open [http://localhost:8000](http://localhost:8000). Guest play, Adaptive, and Dictionary work in the browser. Sign-in needs the Worker.

## Screenshots

![Menu](Assets/images/readme-menu.png)
![Game](Assets/images/readme-game.png)
![Stats](Assets/images/readme-stats.png)

## Project structure

- `index.html` — main menu: mode and song selection, sign-in, and account creation
- `FrontEnd/game.html` — one typing round, scoring, and the end-of-round summary
- `FrontEnd/user_stats.html` — scores, games played, and accuracy
- `FrontEnd/dictionary.js` — grade packs for Dictionary mode
- `FrontEnd/english-five.js` — five-letter American English words
- `songs/` — song lists by difficulty
- `Assets/` — images and audio
- `CSS/` — layout and control styles

## Contributors

- Chan Rain
- Garrett Willis
- Kevin Tieu

## License

See `LICENSE`.

**Last updated:** November 30, 2026
