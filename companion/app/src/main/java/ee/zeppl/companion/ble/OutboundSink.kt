package ee.zeppl.companion.ble

import android.util.Log

/**
 * Single-writer seam for wire-format bytes destined for the cluster.
 *
 * Until the BLE central is wired we just log the hex; once the GATT
 * service exists it overwrites [send] with a write-without-response
 * call. Keeping this as a `var` (rather than a subscriber list) means
 * the notification listener doesn't have to know whether anyone is
 * listening — there's exactly one consumer at any time.
 */
object OutboundSink {

    @Volatile
    var send: (ByteArray) -> Unit = { bytes ->
        Log.d(TAG, bytes.joinToString(" ") { "%02X".format(it) })
    }

    /**
     * Frames that can wait, in order: they go out only while nothing from [send] is
     * queued, so a call still shows at once in the middle of a map download.
     */
    @Volatile
    var sendBulk: (List<ByteArray>) -> Unit = {}

    private const val TAG = "ZepplOutbound"
}
