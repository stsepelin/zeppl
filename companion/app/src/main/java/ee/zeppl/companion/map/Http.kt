package ee.zeppl.companion.map

import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL

/** The server answered, but not with what was asked for. */
class HttpStatusException(val code: Int) : IOException("HTTP $code")

/** Small blocking HTTP for the map services. Throws [IOException] on anything but 200 or 204. */
object Http {
    /** Android's default names the phone model; the map services have no use for it. */
    const val USER_AGENT = "map-client/1"

    fun get(url: String): ByteArray = send(url, null)

    fun postJson(url: String, json: String): ByteArray = send(url, json.toByteArray())

    /** Where `url` redirects to, or null if it doesn't. */
    fun redirect(url: String): String? = open(url).run {
        try {
            instanceFollowRedirects = false
            if (responseCode in 300..399) getHeaderField("Location") else null
        } finally {
            disconnect()
        }
    }

    private fun send(url: String, body: ByteArray?): ByteArray = open(url).run {
        try {
            if (body != null) {
                doOutput = true
                setRequestProperty("Content-Type", "application/json")
                outputStream.use { it.write(body) }
            }
            when (responseCode) {
                200 -> inputStream.use { it.readBytes() }
                204 -> ByteArray(0) // nothing there, e.g. a map tile of open sea
                else -> throw HttpStatusException(responseCode)
            }
        } finally {
            disconnect()
        }
    }

    private fun open(url: String) = (URL(url).openConnection() as HttpURLConnection).apply {
        connectTimeout = 5_000
        readTimeout = 10_000
        setRequestProperty("User-Agent", USER_AGENT)
    }
}
