package com.example.carddeckworkout

/*
 * Author: Kevin Tieu
 * Personal project — 52 Workout Deck
 * Main screen for assigning exercises to suits and starting a workout.
 */

import android.content.Intent
import android.content.SharedPreferences
import android.os.Bundle
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.Spinner
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity

class MainActivity : AppCompatActivity() {

    private lateinit var prefs: SharedPreferences
    private val exercises = arrayOf(
        "Push-ups (knee)",
        "Push-ups (regular)",
        "Push-ups (diamond)",
        "Squats (regular)",
        "Squats (jump)",
        "Superman holds (seconds)",
        "Superman pulls",
        "Planks (seconds)",
        "Burpees",
        "Mountain climbers",
        "Sit-ups"
    )

    /*
     * Sets up the main screen, loads saved settings, and wires the buttons.
     * savedInstanceState - previous state if the activity was recreated
     * return nothing
     */
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        supportActionBar?.apply {
            setDisplayShowCustomEnabled(true)
            setDisplayShowTitleEnabled(false)
            val titleView = android.widget.TextView(this@MainActivity).apply {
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

        val progressText = findViewById<TextView>(R.id.progressText)
        val completed = prefs.getInt("completed_decks", 0)
        progressText.text = "Completed sessions: $completed"

        val spinnerSpades = findViewById<Spinner>(R.id.spinnerSpades)
        val spinnerHearts = findViewById<Spinner>(R.id.spinnerHearts)
        val spinnerDiamonds = findViewById<Spinner>(R.id.spinnerDiamonds)
        val spinnerClubs = findViewById<Spinner>(R.id.spinnerClubs)
        val spinnerDeckSize = findViewById<Spinner>(R.id.spinnerDeckSize)
        val spinnerAceValue = findViewById<Spinner>(R.id.spinnerAceValue)

        val adapter = ArrayAdapter(this, R.layout.spinner_item, exercises)
        adapter.setDropDownViewResource(R.layout.spinner_dropdown_item)
        spinnerSpades.adapter = adapter
        spinnerHearts.adapter = adapter
        spinnerDiamonds.adapter = adapter
        spinnerClubs.adapter = adapter

        val deckSizes = arrayOf(
            "Full deck (52 cards)",
            "Half deck (2–7 + 2 random 8s)",
            "Up to 7 (cards 2–7 only)"
        )
        val deckAdapter = ArrayAdapter(this, R.layout.spinner_item, deckSizes)
        deckAdapter.setDropDownViewResource(R.layout.spinner_dropdown_item)
        spinnerDeckSize.adapter = deckAdapter

        val aceValues = arrayOf("Ace = 1", "Ace = 14")
        val aceAdapter = ArrayAdapter(this, R.layout.spinner_item, aceValues)
        aceAdapter.setDropDownViewResource(R.layout.spinner_dropdown_item)
        spinnerAceValue.adapter = aceAdapter

        // Force correct defaults once (clears old saved selections)
        if (!prefs.getBoolean("defaults_v2", false)) {
            prefs.edit()
                .putInt("suit_spades", 1)
                .putInt("suit_hearts", 3)
                .putInt("suit_diamonds", 7)
                .putInt("suit_clubs", 5)
                .putBoolean("defaults_v2", true)
                .apply()
        }

        // Restore last selections (defaults: Push-ups, Squats, Planks, Superman holds)
        spinnerSpades.setSelection(prefs.getInt("suit_spades", 1))      // Push-ups (regular)
        spinnerHearts.setSelection(prefs.getInt("suit_hearts", 3))      // Squats (regular)
        spinnerDiamonds.setSelection(prefs.getInt("suit_diamonds", 7))  // Planks (seconds)
        spinnerClubs.setSelection(prefs.getInt("suit_clubs", 5))        // Superman holds (seconds)
        spinnerDeckSize.setSelection(prefs.getInt("deck_size", 0))
        spinnerAceValue.setSelection(prefs.getInt("ace_value", 1))

        findViewById<Button>(R.id.statsButton).setOnClickListener {
            val completed = prefs.getInt("completed_decks", 0)
            val totalCards = prefs.getInt("total_cards", 0)
            android.app.AlertDialog.Builder(this)
                .setTitle("Statistics")
                .setMessage("Completed sessions: $completed\nTotal cards completed: $totalCards")
                .setPositiveButton("OK", null)
                .show()
        }

        findViewById<Button>(R.id.exportButton).setOnClickListener {
            exportCsv()
        }

        findViewById<Button>(R.id.customizeButton).setOnClickListener {
            startActivity(Intent(this, CustomDeckActivity::class.java))
        }

        findViewById<Button>(R.id.startButton).setOnClickListener {
            prefs.edit()
                .putInt("suit_spades", spinnerSpades.selectedItemPosition)
                .putInt("suit_hearts", spinnerHearts.selectedItemPosition)
                .putInt("suit_diamonds", spinnerDiamonds.selectedItemPosition)
                .putInt("suit_clubs", spinnerClubs.selectedItemPosition)
                .putInt("deck_size", spinnerDeckSize.selectedItemPosition)
                .putInt("ace_value", spinnerAceValue.selectedItemPosition)
                .putInt("current_index", 0)
                .apply()

            val intent = Intent(this, WorkoutActivity::class.java)
            intent.putExtra("spades", spinnerSpades.selectedItem.toString())
            intent.putExtra("hearts", spinnerHearts.selectedItem.toString())
            intent.putExtra("diamonds", spinnerDiamonds.selectedItem.toString())
            intent.putExtra("clubs", spinnerClubs.selectedItem.toString())
            intent.putExtra("deck_size", spinnerDeckSize.selectedItemPosition)
            intent.putExtra("ace_is_high", spinnerAceValue.selectedItemPosition == 1)
            startActivity(intent)
        }
    }

    override fun onResume() {
        super.onResume()
        val completed = prefs.getInt("completed_decks", 0)
        findViewById<TextView>(R.id.progressText).text = "Completed sessions: $completed"
    }

    /*
     * Shares the workout CSV file if it exists.
     * return nothing
     */
    private fun exportCsv() {
        val file = java.io.File(getExternalFilesDir(null), "workout_log.csv")
        if (!file.exists()) {
            android.widget.Toast.makeText(this, "No sessions logged yet", android.widget.Toast.LENGTH_SHORT).show()
            return
        }
        try {
            val intent = android.content.Intent(android.content.Intent.ACTION_SEND).apply {
                type = "text/csv"
                putExtra(android.content.Intent.EXTRA_STREAM, androidx.core.content.FileProvider.getUriForFile(
                    this@MainActivity,
                    "${packageName}.fileprovider",
                    file
                ))
                addFlags(android.content.Intent.FLAG_GRANT_READ_URI_PERMISSION)
            }
            startActivity(android.content.Intent.createChooser(intent, "Export CSV"))
        } catch (e: Exception) {
            android.widget.Toast.makeText(this, "Export failed: ${e.message}", android.widget.Toast.LENGTH_LONG).show()
        }
    }
}
