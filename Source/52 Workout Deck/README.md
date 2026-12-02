# Deck of Pain - 52 Card Workout

A simple Android app that turns a standard 52-card deck into a bodyweight workout.

## Features
- Assign any exercise to each suit (Spades, Hearts, Diamonds, Clubs)
- Built-in variations for push-ups, squats, Superman holds, and planks
- Choose deck size: full (52), half (2–7 + 2 random 8s), or up to 7 (24 cards)
- Fresh random shuffle (new seed) every time you start
- Tap the screen to advance to the next card
- Tracks total completed sessions

## Card values
- 2–10 = face value
- Jack / Queen / King = 11/12/13
- Ace = 1 or 14
- Exercises containing “seconds” use the number as hold time

## How to build the APK
1. Install [Android Studio](https://developer.android.com/studio)
2. Open this folder (`CardDeckWorkout`) in Android Studio
3. Let it sync Gradle
4. Connect a phone or use an emulator
5. Run the app, or Build → Generate Signed Bundle / APK

## Default suit mapping (can be changed)
- ♠ Spades → Push-ups (regular)
- ♥ Hearts → Squats (regular)
- ♦ Diamonds → Planks (seconds)
- ♣ Clubs → Superman holds (seconds)

The completed-decks counter is stored on the device and persists across launches.
