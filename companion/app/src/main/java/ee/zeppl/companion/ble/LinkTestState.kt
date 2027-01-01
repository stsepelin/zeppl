package ee.zeppl.companion.ble

import android.os.SystemClock
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue

/** Runs the throughput test and holds its latest result. Observable singleton like [DtcState]. */
object LinkTestState {
    const val TIMEOUT_MS = 90_000L

    var running: Boolean by mutableStateOf(false)
        private set
    var timedOut: Boolean by mutableStateOf(false)
        private set
    var result: LinkTestCodec.Result? by mutableStateOf(null)
        private set

    /** Uptime clock, so leaving the screen doesn't stop the timeout. */
    var startedAtMs = 0L
        private set

    fun run() {
        startedAtMs = SystemClock.uptimeMillis()
        running = true
        timedOut = false
        result = null
        OutboundSink.send(LinkTestCodec.start())
        repeat(LinkTestCodec.PACKETS) { OutboundSink.send(LinkTestCodec.data()) }
        OutboundSink.send(LinkTestCodec.end())
    }

    fun apply(r: LinkTestCodec.Result) {
        if (!running) return
        if (SystemClock.uptimeMillis() - startedAtMs > TIMEOUT_MS) return timeout()
        running = false
        result = r
    }

    /** No answer: the link dropped, or the cluster runs firmware without the test. */
    fun timeout() {
        running = false
        timedOut = true
    }
}
