package ee.zeppl.companion.map

import kotlinx.coroutines.runBlocking
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import java.io.IOException

@RunWith(RobolectricTestRunner::class)
class MapTileStoreTest {

    @get:Rule val folder = TemporaryFolder()

    private val asked = ArrayList<String>()
    private var online = true
    private var broken = ""
    private var clock = System.currentTimeMillis()

    private fun fetch(url: String): ByteArray {
        asked += url
        if (!online) throw IOException("offline")
        if (broken.isNotEmpty() && url.endsWith(broken)) throw HttpStatusException(404)
        return if (url.endsWith("/planet")) """{"tiles":["https://t/v1/{z}/{x}/{y}.pbf"]}""".toByteArray()
        else ByteArray(0)
    }

    private fun store() = MapTileStore(folder.root, ::fetch) { clock }
    private val id = TileId(37268, 19234)

    @Test fun `one download serves all sixteen tiles`() = runBlocking {
        val s = store()
        assertNotNull(s.tile(id))
        assertNotNull(s.tile(TileId(37271, 19235)))
        assertEquals(listOf("https://tiles.openfreemap.org/planet", "https://t/v1/14/9317/4808.pbf"), asked)
    }

    @Test fun `a stored tile needs no signal, even a stale one`() = runBlocking {
        val first = store().tile(id)!!
        online = false
        asked.clear()
        assertEquals(first.toList(), store().tile(id)!!.toList())
        assertEquals(0, asked.size)
        clock += 100L * 24 * 3600 * 1000
        assertEquals(first.toList(), store().tile(id)!!.toList())
        assertEquals(1, asked.size)
    }

    @Test fun `offline is retried after a pause`() = runBlocking {
        online = false
        val s = store()
        assertNull(s.tile(id))
        assertNull(s.tile(id))
        assertEquals(1, asked.size)
        online = true
        clock += 6_000
        assertNotNull(s.tile(id))
    }

    @Test fun `a stale tile served offline is refreshed once back online`() = runBlocking {
        store().tile(id)
        clock += 100L * 24 * 3600 * 1000
        online = false
        val s = store()
        assertNotNull(s.tile(id))
        online = true
        clock += 6_000
        asked.clear()
        assertNotNull(s.tile(id))
        assertEquals(2, asked.size)
    }

    @Test fun `one broken tile does not hold up the others`() = runBlocking {
        broken = "/9317/4808.pbf"
        val s = store()
        assertNull(s.tile(id))
        assertNotNull(s.tile(TileId(id.x + 4, id.y)))
        asked.clear()
        assertNull(s.tile(id))
        assertEquals(0, asked.size)
    }

    @Test fun `knows what it can answer without the network`() = runBlocking {
        val s = store()
        assertEquals(false, s.isStored(id))
        assertEquals(true, s.prefetch(MapTileStore.parentOf(id)))
        assertEquals(true, s.isStored(id))
        online = false
        assertEquals(false, s.prefetch(TileId(1, 1)))
    }

    @Test fun `a damaged file is downloaded again`() = runBlocking {
        store().tile(id)
        folder.root.listFiles()!!.single().writeBytes(byteArrayOf(0, 9, 1))
        asked.clear()
        assertNotNull(store().tile(id))
        assertEquals(2, asked.size)
    }
}
