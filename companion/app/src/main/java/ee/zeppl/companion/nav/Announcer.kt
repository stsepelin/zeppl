package ee.zeppl.companion.nav

import android.content.Context
import android.telephony.TelephonyManager
import java.util.Locale

/** Decides what the voice says and when: each turn once ahead of time and once at it. */
class Announcer(private val locale: Locale, private val miles: Boolean = false) {
    private var step: Step? = null
    private var said = 0 // 1 = announced ahead, 2 = announced at the turn

    fun update(p: Progress, speed: Double): String? {
        if (p.step != step) {
            step = p.step
            said = 0
        }
        val now = maxOf(speed * 6, 40.0)
        val ahead = maxOf(speed * 25, 300.0)
        return when {
            said < 2 && p.turnMetres <= now -> p.step.say.also { said = 2 }
            said < 1 && p.turnMetres <= ahead && p.turnMetres > now * 2 -> {
                said = 1
                "${inDistance(p.turnMetres)} ${p.step.say}"
            }
            else -> null
        }
    }

    private fun inDistance(metres: Double): String {
        if (miles) return "In ${formatDistance(metres, true).replace("ft", "feet").replace("mi", "miles")}."
        val m = (metres / 50).toInt().coerceAtLeast(1) * 50
        return when (locale.language) {
            "en" -> "In $m meters."
            "ru" -> "Через $m метров."
            "et" -> "$m meetri pärast."
            "de" -> "In $m Metern."
            "fi" -> "$m metrin päästä."
            else -> "$m m."
        }
    }
}

/** "240 m" / "1.2 km", or "700 ft" / "1.2 mi", like the cluster's. */
fun formatDistance(metres: Double, miles: Boolean): String {
    val small = if (miles) metres * 3.281 else metres
    val step = if (small < 250) 10 else 50
    val rounded = Math.round(small / step) * step
    if (rounded < 1000) return "$rounded ${if (miles) "ft" else "m"}"
    val big = metres / if (miles) 1609.0 else 1000.0
    return String.format(Locale.ROOT, if (big < 10) "%.1f" else "%.0f", big) + if (miles) " mi" else " km"
}

/**
 * Whether roads here are measured in miles. Goes by the mobile network's country: a
 * phone set to US English is often nowhere near the US.
 */
fun usesMiles(context: Context): Boolean {
    val network = context.getSystemService(TelephonyManager::class.java)?.networkCountryIso.orEmpty()
    return network.ifEmpty { Locale.getDefault().country }.uppercase(Locale.ROOT) in setOf("US", "GB", "LR", "MM")
}
