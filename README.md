# Programming Portfolio

Kevin Tieu

Selected projects. More work is on [Source](https://github.com/KevinTieu9/Portfolio/tree/main/Source).

## Contents

| Folder | Language | Description |
|--------|----------|-------------|
| `Source/Lockbox/` | C | A command-line utility for file storage, environment handling, binary indexing, logging, process control, and a screen-based file browser. |
| `Source/Multi_Connection_Chat/` | C# | A chat system with a Windows Forms client and a multi-threaded server. Login, send, and receive use separate ports. |
| `Source/Type-Based-Javascript/` | JavaScript | A browser typing game with falling letters, difficulty modes, dictionary packs, accounts, and stats. Live at [type-based-javascript.kevintieu.workers.dev](https://type-based-javascript.kevintieu.workers.dev). |
| `Source/CardDeckWorkout/` | Kotlin | An Android app that turns a 52-card deck into a bodyweight workout with suit-based exercises and session tracking. |

## Build notes

**Lockbox** (Linux or WSL)

```bash
cd Source/Lockbox
make
./Tieu_K_lockbox
```

**Multi-Connection Chat**

Open the solutions in Visual Studio. Run `ChatServer.Terminal`, then run the GUI client. Log in at `127.0.0.1` with password `secret`.

**Type-Based**

```bash
cd Source/Type-Based-Javascript
python3 -m http.server 8000
```

Open http://localhost:8000. Accounts and saved stats need the Cloudflare Worker.

**52 Workout Deck**

Open the project in Android Studio and run it on a device or emulator.

## Comment style

Every file has a header naming the author, the course or project, and what the file does. Every function has a header above it stating what it does, its parameters, and what it returns.
