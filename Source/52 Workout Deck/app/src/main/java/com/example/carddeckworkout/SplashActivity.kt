package com.example.carddeckworkout

/*
 * Author: Kevin Tieu
 * Personal project — 52 Workout Deck
 * Shows the app icon briefly, then opens the main screen.
 */

import android.content.Intent
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import androidx.appcompat.app.AppCompatActivity

class SplashActivity : AppCompatActivity() {
    /*
     * Shows the splash image, then starts the main activity.
     * savedInstanceState - previous state if recreated
     * return nothing
     */
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_splash)

        supportActionBar?.apply {
            setDisplayShowCustomEnabled(true)
            setDisplayShowTitleEnabled(false)
            val titleView = android.widget.TextView(this@SplashActivity).apply {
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

        Handler(Looper.getMainLooper()).postDelayed({
            startActivity(Intent(this, MainActivity::class.java))
            finish()
        }, 1200)
    }
}
