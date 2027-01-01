package ee.zeppl.companion.nav

import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner

@RunWith(RobolectricTestRunner::class)
class RouterTest {
    // (38.5, -120.2), (40.7, -120.95), (43.252, -126.453)
    private val shape = "_izlhA~rlgdF_{geC~ywl@_kwzCn`{nI"

    private fun answer(vararg maneuvers: String) =
        """{"trip":{"language":"ru","legs":[{"shape":${JSONObject.quote(shape)},"maneuvers":[${maneuvers.joinToString(",")}]}]}}"""

    @Test fun `reads points, turns and times`() {
        val r = Router.parse(
            answer(
                """{"type":1,"begin_shape_index":0,"end_shape_index":1,"time":60}""",
                """{"type":26,"begin_shape_index":1,"end_shape_index":2,"time":30,"roundabout_exit_count":2,
                    "street_names":["Main","2"],"verbal_pre_transition_instruction":"Take the second exit."}""",
                """{"type":4,"begin_shape_index":2,"end_shape_index":2,"time":0,"instruction":"Arrived."}""",
            ),
        )
        assertEquals(listOf(LatLon(38.5, -120.2), LatLon(40.7, -120.95), LatLon(43.252, -126.453)), r.points)
        assertEquals(
            listOf(
                Step(1, Maneuver.ROUNDABOUT, 2, "Main", "Take the second exit."),
                Step(2, Maneuver.ARRIVE, 0, "", "Arrived."),
            ),
            r.steps,
        )
        assertEquals(listOf(0.0, 60.0, 90.0), r.seconds.toList())
        assertEquals("ru", r.language)
    }

    @Test fun `asks for a motorcycle route from the way the rider faces`() {
        var sent = ""
        Router { _, body ->
            sent = body
            answer("""{"type":4,"begin_shape_index":2,"end_shape_index":2,"time":0}""").toByteArray()
        }.route(LatLon(59.0, 24.0), 90, LatLon(59.1, 24.1), "et")
        val o = JSONObject(sent)
        assertEquals("motorcycle", o.getString("costing"))
        assertEquals("et", o.getString("language"))
        assertEquals(90, o.getJSONArray("locations").getJSONObject(0).getInt("heading"))
        assertFalse(o.getJSONArray("locations").getJSONObject(1).has("heading"))
    }
}
