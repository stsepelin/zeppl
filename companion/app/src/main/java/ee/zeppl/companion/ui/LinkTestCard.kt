package ee.zeppl.companion.ui

import android.os.SystemClock
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import ee.zeppl.companion.ble.BleConnState
import ee.zeppl.companion.ble.BleState
import ee.zeppl.companion.ble.LinkTestCodec
import ee.zeppl.companion.ble.LinkTestState
import kotlinx.coroutines.delay

private const val TIMEOUT_MS = 90_000L

@Composable
fun LinkTestCard() {
    LaunchedEffect(LinkTestState.running) {
        if (LinkTestState.running) {
            delay(LinkTestState.startedAtMs + TIMEOUT_MS - SystemClock.uptimeMillis())
            LinkTestState.timeout()
        }
    }
    SectionCard(title = "Bluetooth speed") {
        Text(
            when {
                LinkTestState.running -> "Sending..."
                LinkTestState.timedOut -> "No answer from the cluster. Check the link and its firmware."
                else -> "Measures how fast the phone can send map data to the cluster."
            },
            style = MaterialTheme.typography.bodyMedium,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
        LinkTestState.result?.let { r ->
            InfoRow("Speed", r.bytesPerSecond?.let { "%.1f KB/s".format(it / 1000.0) } ?: "-")
            InfoRow("Time", "%.1f s".format(r.elapsedMs / 1000.0))
            InfoRow("Lost packets", "${r.lost} of ${LinkTestCodec.PACKETS}")
        }
        Spacer(Modifier.height(8.dp))
        Button(
            onClick = { LinkTestState.run() },
            enabled = !LinkTestState.running && BleState.conn == BleConnState.CONNECTED,
            modifier = Modifier.fillMaxWidth(),
        ) { Text("Run speed test") }
    }
}
