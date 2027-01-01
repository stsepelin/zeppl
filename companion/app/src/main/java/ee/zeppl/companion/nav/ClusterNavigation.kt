package ee.zeppl.companion.nav

import ee.zeppl.companion.ble.OutboundSink
import java.time.LocalTime
import kotlin.math.roundToInt

/**
 * Keeps the cluster's route and guidance up to date. It holds [NavCodec.MAX_POINTS],
 * so it gets the stretch ahead, and the next one well before that runs out.
 */
class ClusterNavigation(
    private val send: (ByteArray) -> Unit = { OutboundSink.send(it) },
    private val sendBulk: (List<ByteArray>) -> Unit = { OutboundSink.sendBulk(it) },
    private val stretch: Int = NavCodec.MAX_POINTS,
) {
    private var line: NavCodec.Line? = null
    private var id = 0
    private var from = -1 // index in `line` of the stretch's first point; -1 = not sent
    private var last: ByteArray? = null

    fun follow(route: Route) {
        line = NavCodec.line(route)
        from = -1
    }

    fun update(state: NavState, p: Progress) {
        val l = line ?: return
        val here = RouteFollower.indexAt(l.metres, p.along)
        val end = from + stretch
        if (from < 0 || (end < l.points.size && l.metres[end - 1] - p.along < RENEW_M)) sendStretch(l, here)
        val eta = LocalTime.now().plusSeconds(p.leftSeconds.toLong())
        last = NavCodec.encodeGuidance(
            state, p.step, id, (here - from).coerceAtLeast(0), p.turnMetres.roundToInt(),
            p.leftMetres.roundToInt(), p.leftSeconds.roundToInt(), eta.hour * 60 + eta.minute,
        ).also(send)
    }

    fun stop() {
        if (line == null) return
        line = null
        last = null
        send(NavCodec.encodeGuidance(NavState.OFF, null, id, 0, 0, 0, 0, 0))
    }

    /** Start over with a cluster that has just connected. */
    fun resend() {
        from = -1
        last?.let(send)
    }

    private fun sendStretch(l: NavCodec.Line, here: Int) {
        from = (here - BEHIND).coerceAtLeast(0)
        id = (id + 1) and 0xFF
        sendBulk(NavCodec.encodeRoute(id, l.points.subList(from, minOf(from + stretch, l.points.size))))
    }

    private companion object {
        const val BEHIND = 10 // points kept behind the rider, for the part already ridden
        const val RENEW_M = 3000.0
    }
}
