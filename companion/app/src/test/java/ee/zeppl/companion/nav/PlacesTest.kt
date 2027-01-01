package ee.zeppl.companion.nav

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner

@RunWith(RobolectricTestRunner::class)
class PlacesTest {
    private val spot = LatLon(59.4372, 24.7536)

    @Test fun `search names an address by its street and hides exact position`() {
        var url = ""
        val found = PlaceSearch { u ->
            url = u
            """{"features":[
                {"geometry":{"coordinates":[24.7536,59.4372]},"properties":{"street":"Viru","housenumber":"4","city":"Tallinn","country":"Eesti"}},
                {"geometry":{"coordinates":[24.75,59.43]},"properties":{"name":"Viru Keskus","street":"Viru väljak","city":"Tallinn"}},
                {"geometry":{"coordinates":[1,2]},"properties":{"country":"Eesti"}}]}""".toByteArray()
        }.find("viru 4", LatLon(59.43721, 24.75364))
        assertEquals(
            listOf(
                Place("Viru 4", "Tallinn, Eesti", spot),
                Place("Viru Keskus", "Viru väljak, Tallinn", LatLon(59.43, 24.75)),
            ),
            found,
        )
        assertTrue(url, url.endsWith("q=viru+4&lat=59.44&lon=24.75"))
    }

    private fun read(text: String, vararg redirects: Pair<String, String>) =
        SharedPlace { redirects.toMap()[it] }.read(text)

    @Test fun `geo links`() {
        assertEquals(SharedPlace.Spot(spot, null), read("geo:59.4372,24.7536?z=15"))
        assertEquals(SharedPlace.Spot(spot, "Old Town"), read("geo:0,0?q=59.4372,24.7536(Old+Town)"))
        assertEquals(SharedPlace.Query("Viru 4, Tallinn"), read("geo:0,0?q=Viru+4,+Tallinn"))
        assertNull(read("geo:0,0"))
    }

    @Test fun `a place shared from Google Maps`() = assertEquals(
        SharedPlace.Spot(spot, "Viru Gate"),
        read(
            "Viru Gate\nhttps://maps.app.goo.gl/abc",
            "https://maps.app.goo.gl/abc" to
                "https://www.google.com/maps/place/Viru+Gate/@59.1,24.1,17z/data=!3m1!4b1!4m5!3m4!1s0x0:0x0!8m2!3d59.4372!4d24.7536",
        ),
    )

    @Test fun `a place shared from Google Maps by way of the consent page`() = assertEquals(
        SharedPlace.Spot(spot, null),
        read(
            "https://maps.app.goo.gl/abc",
            "https://maps.app.goo.gl/abc" to
                "https://consent.google.com/m?continue=https%3A%2F%2Fmaps.google.com%2Fmaps%3Fq%3D59.4372%2C24.7536%26hl%3Den&gl=EE",
        ),
    )

    @Test fun `a place shared from Apple Maps`() {
        assertEquals(SharedPlace.Spot(spot, null), read("https://maps.apple.com/?ll=59.4372,24.7536&t=m"))
        assertEquals(
            SharedPlace.Spot(spot, "Viru"),
            read("Viru https://maps.apple.com/place?coordinate=59.4372,24.7536&name=Viru"),
        )
    }

    @Test fun `plain text is searched for, and other sites are left alone`() {
        assertEquals(SharedPlace.Query("Viru 4"), read(" Viru 4 "))
        assertEquals(SharedPlace.Query("Look"), SharedPlace { error("asked $it") }.read("Look https://example.com/x"))
        assertNull(read(" "))
    }
}
