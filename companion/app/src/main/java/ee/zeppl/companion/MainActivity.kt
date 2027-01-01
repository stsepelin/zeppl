package ee.zeppl.companion

import android.content.Intent
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import ee.zeppl.companion.ui.App
import ee.zeppl.companion.ui.MapRequest

// Single-activity host. Real work lives in the foreground service +
// notification listener; the activity only shows status, exposes the
// permission-grant flow, and lets the user pick which apps forward.
class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        if (savedInstanceState == null) openPlace(intent)
        setContent { App() }
    }

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        openPlace(intent)
    }

    /** A place shared from another app, such as Google Maps, or a `geo:` link. */
    private fun openPlace(intent: Intent) {
        MapRequest.text = when (intent.action) {
            Intent.ACTION_SEND -> intent.getStringExtra(Intent.EXTRA_TEXT)
            Intent.ACTION_VIEW -> intent.dataString
            else -> null
        } ?: return
    }
}
