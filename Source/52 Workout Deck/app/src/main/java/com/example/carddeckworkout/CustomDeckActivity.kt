package com.example.carddeckworkout

/*
 * Author: Kevin Tieu
 * Personal project — 52 Workout Deck
 * Lets the user select individual cards for a custom deck.
 */

import android.content.SharedPreferences
import android.os.Bundle
import android.widget.Button
import android.widget.CheckBox
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity

class CustomDeckActivity : AppCompatActivity() {

    private lateinit var prefs: SharedPreferences
    private val ranks = listOf("2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A")
    private val suits = listOf("♣", "♦", "♥", "♠")
    private val checkboxes = mutableMapOf<String, CheckBox>()

    /*
     * Builds the card selection grid and wires the save button.
     * savedInstanceState - previous state if recreated
     * return nothing
     */
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_custom_deck)

        prefs = getSharedPreferences("DeckPrefs", MODE_PRIVATE)
        val cardGrid = findViewById<LinearLayout>(R.id.cardGrid)
        val cardCountText = findViewById<TextView>(R.id.cardCountText)
        val cbJokers = findViewById<CheckBox>(R.id.cbJokers)

        // Header row
        val header = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        header.addView(TextView(this).apply { layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f) })
        suits.forEach { suit ->
            header.addView(TextView(this).apply {
                text = suit
                setTextColor(if (suit == "♦" || suit == "♥") 0xFFFF5252.toInt() else 0xFFFFFFFF.toInt())
                gravity = android.view.Gravity.CENTER
                layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            })
        }
        cardGrid.addView(header)

        // One row per rank
        ranks.forEach { rank ->
            val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
            row.addView(TextView(this).apply {
                text = rank
                setTextColor(0xFFFFFFFF.toInt())
                gravity = android.view.Gravity.CENTER
                layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            })
            suits.forEach { suit ->
                val key = "$rank$suit"
                val cb = CheckBox(this).apply {
                    isChecked = prefs.getBoolean("card_$key", true)
                    layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
                    setOnCheckedChangeListener { _, _ -> updateCount(cardCountText, cbJokers) }
                }
                checkboxes[key] = cb
                row.addView(cb)
            }
            cardGrid.addView(row)
        }

        cbJokers.isChecked = prefs.getBoolean("inc_jokers", false)
        cbJokers.setOnCheckedChangeListener { _, _ -> updateCount(cardCountText, cbJokers) }
        updateCount(cardCountText, cbJokers)

        findViewById<Button>(R.id.btnFull).setOnClickListener {
            setAll(true)
        }
        findViewById<Button>(R.id.btnHalf).setOnClickListener {
            setHalf()
        }
        findViewById<Button>(R.id.btnUpTo7).setOnClickListener {
            setUpTo7()
        }

        findViewById<Button>(R.id.saveCustomButton).setOnClickListener {
            val editor = prefs.edit()
            checkboxes.forEach { (key, cb) -> editor.putBoolean("card_$key", cb.isChecked) }
            editor.putBoolean("inc_jokers", cbJokers.isChecked)
            editor.putBoolean("use_custom", true)
            editor.apply()
            Toast.makeText(this, "Custom deck saved", Toast.LENGTH_SHORT).show()
            finish()
        }
    }

    private fun setAll(checked: Boolean) {
        checkboxes.values.forEach { it.isChecked = checked }
        updateCount(findViewById(R.id.cardCountText), findViewById(R.id.cbJokers))
    }

    private fun setHalf() {
        val low = listOf("2", "3", "4", "5", "6", "7")
        checkboxes.forEach { (key, cb) ->
            val rank = key.dropLast(1)
            cb.isChecked = rank in low
        }
        // add two random 8s
        val eightKeys = suits.map { "8$it" }.shuffled().take(2)
        eightKeys.forEach { checkboxes[it]?.isChecked = true }
        updateCount(findViewById(R.id.cardCountText), findViewById(R.id.cbJokers))
    }

    private fun setUpTo7() {
        val low = listOf("2", "3", "4", "5", "6", "7")
        checkboxes.forEach { (key, cb) ->
            val rank = key.dropLast(1)
            cb.isChecked = rank in low
        }
        updateCount(findViewById(R.id.cardCountText), findViewById(R.id.cbJokers))
    }

    private fun updateCount(textView: TextView, jokers: CheckBox) {
        var count = checkboxes.values.count { it.isChecked }
        if (jokers.isChecked) count += 2
        textView.text = "$count cards selected"
    }
}
