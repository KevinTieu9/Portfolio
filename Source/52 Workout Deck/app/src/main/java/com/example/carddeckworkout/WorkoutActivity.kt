package com.example.carddeckworkout

/*
 * Author: Kevin Tieu
 * Personal project — 52 Workout Deck
 * Displays cards one at a time and tracks the workout session.
 */

import android.content.SharedPreferences
import android.os.Bundle
import android.widget.FrameLayout
import android.widget.TextView
import android.widget.ImageView
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import kotlin.random.Random

data class Card(val rank: String, val suit: String, val value: Int, val exercise: String)

class WorkoutActivity : AppCompatActivity() {

    private lateinit var deck: MutableList<Card>
    private var currentIndex = 0
    private lateinit var prefs: SharedPreferences

    private lateinit var cardImage: ImageView
    private lateinit var exerciseName: TextView
    private lateinit var repsText: TextView
    private lateinit var cardsLeft: TextView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_workout)

        supportActionBar?.apply {
            setDisplayShowCustomEnabled(true)
            setDisplayShowTitleEnabled(false)
            val titleView = android.widget.TextView(this@WorkoutActivity).apply {
                text = "52 Workout Deck"
                setTextColor(android.graphics.Color.WHITE)
                textSize = 20f
                gravity = android.view.Gravity.CENTER
            }
            val params = androidx.appcompat.app.ActionBar.LayoutParams(
                androidx.appcompat.app.ActionBar.LayoutParams.MATCH_PARENT,
                androidx.appcompat.app.ActionBar.LayoutParams.MATCH_PARENT,
                android.view.Gravity.CENTER
            )
            setCustomView(titleView, params)
        }

        prefs = getSharedPreferences("DeckPrefs", MODE_PRIVATE)

        cardImage = findViewById(R.id.cardImage)
        exerciseName = findViewById(R.id.exerciseName)
        repsText = findViewById(R.id.repsText)
        cardsLeft = findViewById(R.id.cardsLeft)

        val suitMap = mapOf<String, String>(
            "♠" to (intent.getStringExtra("spades") ?: "Push-ups (regular)"),
            "♥" to (intent.getStringExtra("hearts") ?: "Squats (regular)"),
            "♦" to (intent.getStringExtra("diamonds") ?: "Planks (seconds)"),
            "♣" to (intent.getStringExtra("clubs") ?: "Superman holds (seconds)")
        )

        val aceIsHigh = intent.getBooleanExtra("ace_is_high", true)
        val aceValue = if (aceIsHigh) 14 else 1

        val deckSizeMode = intent.getIntExtra("deck_size", 0)

        // New random seed every time this activity starts
        deck = buildAndShuffleDeck(suitMap, deckSizeMode, aceValue)
        showCurrentCard()

        findViewById<FrameLayout>(R.id.rootLayout).setOnClickListener {
            currentIndex++
            prefs.edit().putInt("current_index", currentIndex).apply()
            if (currentIndex >= deck.size) {
                // Deck finished
                val completed = prefs.getInt("completed_decks", 0) + 1
                val totalCards = prefs.getInt("total_cards", 0) + deck.size
                prefs.edit()
                    .putInt("completed_decks", completed)
                    .putInt("total_cards", totalCards)
                    .putInt("current_index", 0)
                    .apply()
                logSession(deck.size)
                Toast.makeText(this, "Deck complete! Total sessions: $completed", Toast.LENGTH_LONG).show()
                finish()
            } else {
                showCurrentCard()
            }
        }
    }

    /*
     * Builds and shuffles the deck according to the selected size and custom rules.
     * suitMap - map of suit symbol to exercise name
     * deckSizeMode - 0 full, 1 half, 2 up to 7
     * aceValue - numeric value to use for aces
     * return the shuffled list of cards
     */
    private fun buildAndShuffleDeck(suitMap: Map<String, String>, deckSizeMode: Int, aceValue: Int): MutableList<Card> {
        val allRanks = listOf(
            "2" to 2, "3" to 3, "4" to 4, "5" to 5, "6" to 6, "7" to 7,
            "8" to 8, "9" to 9, "10" to 10,
            "J" to 11, "Q" to 12, "K" to 13, "A" to aceValue
        )

        val cards = mutableListOf<Card>()
        if (prefs.getBoolean("use_custom", false)) {
            val allRanks = listOf(
                "2" to 2, "3" to 3, "4" to 4, "5" to 5, "6" to 6, "7" to 7,
                "8" to 8, "9" to 9, "10" to 10,
                "J" to 11, "Q" to 12, "K" to 13, "A" to aceValue
            )
            val suits = listOf("♣", "♦", "♥", "♠")
            for ((rank, value) in allRanks) {
                for (suit in suits) {
                    if (prefs.getBoolean("card_$rank$suit", true)) {
                        val exercise = suitMap[suit] ?: "Unknown"
                        cards.add(Card(rank, suit, value, exercise))
                    }
                }
            }
            if (prefs.getBoolean("inc_jokers", false)) {
                cards.add(Card("JO", "★", 15, "Joker challenge"))
                cards.add(Card("JO", "☆", 15, "Joker challenge"))
            }
        } else {
            // existing non-custom logic
            val allRanks = listOf(
                "2" to 2, "3" to 3, "4" to 4, "5" to 5, "6" to 6, "7" to 7,
                "8" to 8, "9" to 9, "10" to 10,
                "J" to 11, "Q" to 12, "K" to 13, "A" to aceValue
            )
            val ranks = when (deckSizeMode) {
                2 -> allRanks.take(6)
                else -> allRanks
            }
            val suits = listOf("♠", "♥", "♦", "♣")
            for (suit in suits) {
                val exercise = suitMap[suit] ?: "Unknown"
                for ((rank, value) in ranks) {
                    cards.add(Card(rank, suit, value, exercise))
                }
            }
            if (deckSizeMode == 1) {
                cards.clear()
                val lowRanks = allRanks.take(6)
                for (suit in suits) {
                    val exercise = suitMap[suit] ?: "Unknown"
                    for ((rank, value) in lowRanks) {
                        cards.add(Card(rank, suit, value, exercise))
                    }
                }
                val eightSuits = suits.shuffled(Random(System.currentTimeMillis())).take(2)
                for (suit in eightSuits) {
                    val exercise = suitMap[suit] ?: "Unknown"
                    cards.add(Card("8", suit, 8, exercise))
                }
            }
        }

        cards.shuffle(Random(System.currentTimeMillis()))

        // Avoid the same suit twice in a row.
        // If the deck size is odd, only the final pair is allowed to share a suit when no other swap is possible.
        val allowFinalRepeat = cards.size % 2 != 0
        for (i in 1 until cards.size) {
            if (cards[i].suit == cards[i - 1].suit) {
                val isFinalPair = allowFinalRepeat && i == cards.size - 1
                if (isFinalPair) continue

                var swapped = false
                for (j in i + 1 until cards.size) {
                    if (cards[j].suit != cards[i - 1].suit) {
                        val temp = cards[i]
                        cards[i] = cards[j]
                        cards[j] = temp
                        swapped = true
                        break
                    }
                }
                // If no swap was possible and this is not the final pair, leave it
                // (can happen with heavily unbalanced custom decks)
            }
        }
        return cards
    }

    /*
     * Updates the screen to show the current card, exercise, and remaining count.
     * return nothing
     */
    private fun showCurrentCard() {
        if (currentIndex >= deck.size) return
        val card = deck[currentIndex]

        // Load card image if available
        val resourceName = getCardResourceName(card.rank, card.suit)
        val resId = resources.getIdentifier(resourceName, "drawable", packageName)
        if (resId != 0) {
            cardImage.setImageResource(resId)
            cardImage.visibility = ImageView.VISIBLE
        } else {
            // Fallback: show rank and suit as text if image missing
            cardImage.setImageResource(android.R.color.transparent)
            cardImage.visibility = ImageView.INVISIBLE
        }

        exerciseName.text = card.exercise

        val unit = if (card.exercise.contains("seconds", ignoreCase = true)) "seconds" else "reps"
        repsText.text = "${card.value} $unit"

        val remaining = deck.size - currentIndex - 1
        cardsLeft.text = if (remaining == 0) "Last card" else "$remaining cards remaining"
    }

    /*
     * Converts a rank and suit into the drawable resource name.
     * rank - card rank string
     * suit - card suit symbol
     * return the resource name string
     */
    private fun getCardResourceName(rank: String, suit: String): String {
        val rankCode = when (rank) {
            "A" -> "a"
            "J" -> "j"
            "Q" -> "q"
            "K" -> "k"
            else -> rank.lowercase()
        }
        val suitCode = when (suit) {
            "♠" -> "s"
            "♥" -> "h"
            "♦" -> "d"
            "♣" -> "c"
            else -> "s"
        }
        return "card_${rankCode}${suitCode}"
    }

    /*
     * Appends a completed session to the CSV log file.
     * cardCount - number of cards in the finished deck
     * return nothing
     */
    private fun logSession(cardCount: Int) {
        try {
            val file = java.io.File(getExternalFilesDir(null), "workout_log.csv")
            val isNew = !file.exists()
            file.appendText(
                (if (isNew) "date,cards,ace_value\n" else "") +
                "${java.text.SimpleDateFormat("yyyy-MM-dd HH:mm", java.util.Locale.US).format(java.util.Date())},$cardCount,\n"
            )
        } catch (_: Exception) {}
    }
}
