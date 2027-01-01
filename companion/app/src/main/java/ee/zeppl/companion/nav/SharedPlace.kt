package ee.zeppl.companion.nav

import ee.zeppl.companion.map.Http
import java.net.URI
import java.net.URLDecoder

/**
 * Reads a place out of what other apps hand over: a `geo:` link, or the text Google
 * Maps and Apple Maps share.
 */
class SharedPlace(private val redirect: (String) -> String? = Http::redirect) {

    sealed interface Found
    data class Spot(val at: LatLon, val name: String?) : Found
    data class Query(val text: String) : Found

    /** Blocking: short links have to be looked up. */
    fun read(text: String): Found? {
        if (text.startsWith("geo:")) return geo(text)
        val link = LINK.find(text)?.value ?: return text.trim().ifEmpty { null }?.let(::Query)
        val title = text.replace(link, "").lines().map(String::trim).firstOrNull(String::isNotEmpty)
        return url(expand(link), title) ?: title?.let(::Query)
    }

    private fun expand(link: String): String {
        var url = link
        repeat(5) {
            val host = runCatching { URI(url).host }.getOrNull() ?: return url
            if (HOSTS.none { host == it || host.endsWith(".$it") }) return url
            url = redirect(url) ?: return url
        }
        return url
    }

    private fun geo(uri: String): Found? {
        val body = uri.removePrefix("geo:")
        val query = Regex("[?&]q=([^&]+)").find(body)?.let { URLDecoder.decode(it.groupValues[1], "UTF-8") }
        val name = query?.let { Regex("\\((.+)\\)").find(it)?.groupValues?.get(1) }
        val at = query?.let(::pair) ?: pair(body)?.takeIf { it.lat != 0.0 || it.lon != 0.0 }
        return when {
            at != null -> Spot(at, name)
            query != null -> Query(query)
            else -> null
        }
    }

    private fun url(raw: String, title: String?): Found? {
        // A consent page carries the real address in `continue`.
        val url = Regex("[?&]continue=([^&]+)").find(raw)
            ?.let { URLDecoder.decode(it.groupValues[1], "UTF-8") } ?: raw
        val name = Regex("/place/([^/@?]+)").find(url)?.let { URLDecoder.decode(it.groupValues[1], "UTF-8") }
        Regex("!3d($NUMBER)!4d($NUMBER)").findAll(url).lastOrNull()?.let { return Spot(latLon(it), title ?: name) }
        for (key in listOf("q", "query", "ll", "daddr", "destination", "coordinate")) {
            val value = Regex("[?&]$key=([^&]+)").find(url)?.let { URLDecoder.decode(it.groupValues[1], "UTF-8") }
                ?: continue
            return pair(value)?.let { Spot(it, title) } ?: Query(value)
        }
        name?.let { return pair(it)?.let { at -> Spot(at, title) } ?: Query(it) }
        return Regex("@($NUMBER),($NUMBER)").find(url)?.let { Spot(latLon(it), title) }
    }

    private fun pair(s: String): LatLon? = Regex("^\\s*($NUMBER),\\s*($NUMBER)").find(s)?.let(::latLon)
        ?.takeIf { it.lat in -90.0..90.0 && it.lon in -180.0..180.0 }

    private fun latLon(m: MatchResult) = LatLon(m.groupValues[1].toDouble(), m.groupValues[2].toDouble())

    private companion object {
        const val NUMBER = "-?\\d+(?:\\.\\d+)?"
        val LINK = Regex("https?://\\S+")
        val HOSTS = listOf("goo.gl", "google.com", "maps.apple", "apple.com")
    }
}
