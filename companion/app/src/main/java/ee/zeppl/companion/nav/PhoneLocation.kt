package ee.zeppl.companion.nav

import android.Manifest
import android.annotation.SuppressLint
import android.content.Context
import android.content.pm.PackageManager
import android.location.Location
import android.location.LocationListener
import android.location.LocationManager
import android.os.Looper
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.core.content.ContextCompat

/**
 * The phone's position, shared by the cluster link, the map screen and [Navigator].
 * GPS runs while anyone listens. Main thread only.
 */
object PhoneLocation {

    /** The last position, moved onto the route while navigating. Observable. */
    var last: Location? by mutableStateOf(null)
        private set

    /** Positions come from a pretend ride instead of GPS. */
    var demo = false

    private val listeners = LinkedHashSet<(Location) -> Unit>()
    private var manager: LocationManager? = null
    private val gps = LocationListener { if (!demo) emit(it) }
    private var fixes = 0

    /** Listen, and start GPS if it may run. Call again once permission is granted. */
    @SuppressLint("MissingPermission")
    fun add(context: Context, listener: (Location) -> Unit) {
        listeners += listener
        val app = context.applicationContext
        if (manager != null || !allowed(app)) return
        manager = (app.getSystemService(Context.LOCATION_SERVICE) as LocationManager).also {
            it.requestLocationUpdates(LocationManager.GPS_PROVIDER, 1000L, 0f, gps, Looper.getMainLooper())
        }
    }

    fun remove(listener: (Location) -> Unit) {
        listeners -= listener
        if (listeners.isEmpty()) {
            manager?.removeUpdates(gps)
            manager = null
        }
    }

    /**
     * Ask for a rough position from Wi-Fi and cell towers, for use indoors or before
     * GPS finds satellites. The last known one goes first because a fresh one can
     * take seconds.
     */
    @SuppressLint("MissingPermission")
    fun rough(context: Context) {
        val app = context.applicationContext
        if (!allowed(app) || demo) return
        val lm = app.getSystemService(Context.LOCATION_SERVICE) as LocationManager
        val before = fixes
        val known = lm.getLastKnownLocation(LocationManager.FUSED_PROVIDER)
        if (known != null && System.currentTimeMillis() - known.time < LAST_MAX_AGE_MS) tell(still(known))
        lm.getCurrentLocation(LocationManager.FUSED_PROVIDER, null, app.mainExecutor) { now ->
            if (now != null && fixes == before && !demo) tell(still(now))
        }
    }

    fun emit(location: Location) {
        fixes++
        tell(location)
    }

    private fun tell(location: Location) {
        val shown = Navigator.onFix(location)
        last = shown
        listeners.toList().forEach { it(shown) }
    }

    private fun still(l: Location) = Location(l).apply { removeBearing(); removeSpeed() }

    private fun allowed(context: Context) = ContextCompat.checkSelfPermission(
        context, Manifest.permission.ACCESS_FINE_LOCATION,
    ) == PackageManager.PERMISSION_GRANTED

    private const val LAST_MAX_AGE_MS = 30 * 60 * 1000L
}
