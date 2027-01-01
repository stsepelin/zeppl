package ee.zeppl.companion.nav

import android.content.Context
import android.location.Location
import android.location.LocationManager
import android.os.SystemClock
import android.util.Log
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.MainScope
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.util.Locale
import kotlin.coroutines.cancellation.CancellationException

/**
 * The ride to a destination: finds the route, follows it, finds another when the
 * rider leaves it, and tells the cluster and the voice. Observable by the map
 * screen; outlives it. Main thread only.
 */
object Navigator {
    enum class Phase { IDLE, FINDING, PREVIEW, RIDING, ARRIVED }

    var phase by mutableStateOf(Phase.IDLE)
        private set
    var destination: Place? by mutableStateOf(null)
        private set
    var route: Route? by mutableStateOf(null)
        private set
    var progress: Progress? by mutableStateOf(null)
        private set
    var rerouting by mutableStateOf(false)
        private set
    var error: String? by mutableStateOf(null)
        private set
    var voiceOn by mutableStateOf(true)

    private val scope: CoroutineScope = MainScope()
    private val router = Router()
    private val cluster = ClusterNavigation()
    private var finding: Job? = null
    private var demo: Job? = null
    private var follower: RouteFollower? = null
    private var announcer: Announcer? = null
    private var voice: Voice? = null
    private var raw: Location? = null // before it was moved onto the route
    private var lastFound = 0L
    private var miles = false

    // A ride needs GPS whether or not the map is on the screen.
    private val keepGps: (Location) -> Unit = {}

    /** Show the way to [place]. */
    fun preview(place: Place) {
        stop()
        destination = place
        phase = Phase.FINDING
        find()
    }

    fun start(context: Context, pretend: Boolean = false) {
        val r = route ?: return
        PhoneLocation.add(context, keepGps)
        miles = usesMiles(context)
        voice?.close()
        voice = Voice(context, Locale.forLanguageTag(r.language))
        phase = Phase.RIDING
        follow(r)
        if (pretend) {
            PhoneLocation.demo = true
            demo = scope.launch { ride(r) }
        } else {
            raw?.let(PhoneLocation::emit)
        }
    }

    fun stop() {
        finding?.cancel()
        demo?.cancel()
        PhoneLocation.demo = false
        PhoneLocation.remove(keepGps)
        voice?.close()
        voice = null
        follower = null
        rerouting = false
        error = null
        progress = null
        route = null
        destination = null
        phase = Phase.IDLE
        cluster.stop()
    }

    /** The cluster (re)connected and knows nothing. */
    fun onClusterConnected() = cluster.resend()

    /** Take in a position; returns it moved onto the route while following one. */
    fun onFix(location: Location): Location {
        raw = location
        val f = follower ?: return location
        val speed = location.speed.toDouble()
        val p = f.update(
            LatLon(location.latitude, location.longitude), speed,
            if (location.hasBearing()) location.bearing.toDouble() else null, location.accuracy.toDouble(),
        )
        progress = p
        if (p.arrived) {
            arrive(p)
            return location
        }
        if (p.offRoute) reroute() else rerouting = false
        cluster.update(if (rerouting) NavState.REROUTING else NavState.ON, p)
        if (!p.onRoute) return location
        announcer?.update(p, speed)?.let { if (voiceOn) voice?.say(it) }
        return Location(location).apply {
            latitude = p.at.lat
            longitude = p.at.lon
            if (location.hasBearing()) bearing = p.bearing.toFloat()
        }
    }

    private fun follow(r: Route) {
        route = r
        follower = RouteFollower(r)
        announcer = Announcer(Locale.forLanguageTag(r.language), miles)
        rerouting = false
        cluster.follow(r)
    }

    private fun arrive(p: Progress) {
        follower = null
        phase = Phase.ARRIVED
        cluster.update(NavState.ARRIVED, p)
        if (voiceOn) voice?.say(p.step.say)
        demo?.cancel()
        scope.launch {
            delay(ARRIVED_MS)
            if (phase == Phase.ARRIVED) stop()
        }
    }

    private fun reroute() {
        rerouting = true
        if (finding?.isActive == true || SystemClock.elapsedRealtime() - lastFound < REROUTE_MS) return
        find()
    }

    private fun find() {
        val to = destination ?: return
        finding?.cancel()
        finding = scope.launch {
            lastFound = SystemClock.elapsedRealtime()
            val from = raw ?: run {
                error = "Waiting for this phone's position"
                while (raw == null) delay(300)
                raw!!
            }
            error = null
            try {
                val heading = if (from.hasBearing() && from.speed > 3) from.bearing.toInt() else null
                val language = Locale.getDefault().language
                val r = withContext(Dispatchers.IO) {
                    router.route(LatLon(from.latitude, from.longitude), heading, to.at, language)
                }
                if (phase == Phase.RIDING) {
                    follow(r)
                } else {
                    route = r
                    phase = Phase.PREVIEW
                }
            } catch (e: CancellationException) {
                throw e
            } catch (e: Exception) {
                Log.w(TAG, "no route: $e")
                if (phase == Phase.FINDING) error = "No route found. Check the connection and try again."
            }
        }
    }

    fun retry() {
        if (phase == Phase.FINDING) find()
    }

    /** Ride along [r] without moving, to see it all work at home. */
    private suspend fun ride(r: Route) {
        var at = 0.0
        var speed = 0.0
        while (scope.isActive && at < r.length) {
            val i = RouteFollower.indexAt(r.metres, at).coerceAtMost(r.points.size - 2)
            val t = (at - r.metres[i]) / (r.metres[i + 1] - r.metres[i]).coerceAtLeast(0.01)
            val a = r.points[i]
            val b = r.points[i + 1]
            val turn = r.steps.firstOrNull { r.metres[it.at] > at }?.let { r.metres[it.at] - at } ?: 0.0
            val wanted = if (turn < 60) 7.0 else 18.0
            speed += (wanted - speed).coerceIn(-3.0, 2.0)
            PhoneLocation.emit(Location(LocationManager.GPS_PROVIDER).apply {
                latitude = a.lat + (b.lat - a.lat) * t
                longitude = a.lon + (b.lon - a.lon) * t
                bearing = bearing(a, b).toFloat()
                this.speed = speed.toFloat()
                time = System.currentTimeMillis()
                elapsedRealtimeNanos = SystemClock.elapsedRealtimeNanos()
            })
            delay(1000)
            at += speed
        }
        if (phase == Phase.RIDING) stop()
    }

    private const val TAG = "Navigator"
    private const val REROUTE_MS = 5_000L
    private const val ARRIVED_MS = 15_000L
}
