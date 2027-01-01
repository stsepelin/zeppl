package ee.zeppl.companion.ble

import android.content.Context
import android.location.Location
import ee.zeppl.companion.nav.PhoneLocation

/**
 * Streams the phone's position to the cluster for the map view - the cluster has
 * no GPS of its own. Registered for the life of the BLE link ([BleService]), it
 * sends a LOCATION packet on each fix (~1 Hz, no min displacement), so the map has
 * a steady position even when crawling or stopped. Heading comes from the fix's
 * bearing when moving, else unknown (Android only reports bearing from motion).
 *
 * Background delivery (screen off, app backgrounded) needs the service's
 * LOCATION foreground-service type, which [BleService] adds whenever fine
 * location is granted.
 */
class LocationSender(private val context: Context) {

    private val listener: (Location) -> Unit = { location ->
        val headingCd = if (location.hasBearing()) {
            ((location.bearing * 100).toInt()).mod(36000)
        } else {
            Protocol.HEADING_UNKNOWN
        }
        val speedCms = (location.speed * 100).toInt()
        OutboundSink.send(Protocol.encodeLocation(location.latitude, location.longitude, headingCd, speedCms))
    }

    fun start() = PhoneLocation.add(context, listener)

    /** Get a just connected cluster its map before GPS finds satellites. */
    fun sendRough() = PhoneLocation.rough(context)

    fun stop() = PhoneLocation.remove(listener)
}
