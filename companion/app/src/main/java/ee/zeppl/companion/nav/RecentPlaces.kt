package ee.zeppl.companion.nav

import android.content.Context
import androidx.core.content.edit
import org.json.JSONArray
import org.json.JSONObject

/** The last destinations, newest first. Kept on the phone only. */
object RecentPlaces {
    private const val MAX = 12

    fun all(context: Context): List<Place> = runCatching {
        val a = JSONArray(prefs(context).getString("places", "[]"))
        List(a.length()) { a.getJSONObject(it) }.map {
            Place(it.getString("name"), it.getString("detail"), LatLon(it.getDouble("lat"), it.getDouble("lon")))
        }
    }.getOrDefault(emptyList())

    fun add(context: Context, place: Place) =
        save(context, (listOf(place) + all(context).filter { it.at != place.at }).take(MAX))

    fun remove(context: Context, place: Place) = save(context, all(context) - place)

    private fun save(context: Context, places: List<Place>) = prefs(context).edit {
        putString("places", JSONArray(places.map {
            JSONObject().put("name", it.name).put("detail", it.detail).put("lat", it.at.lat).put("lon", it.at.lon)
        }).toString())
    }

    private fun prefs(context: Context) = context.getSharedPreferences("recent_places", Context.MODE_PRIVATE)
}
