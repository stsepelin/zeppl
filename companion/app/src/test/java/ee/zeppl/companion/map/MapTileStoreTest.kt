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
    private var clock = System.currentTimeMillis()

    private fun fetch(url: String): ByteArray {
        asked += url
        if (!online) throw IOException("offline")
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

    @Test fun `a damaged file is downloaded again`() = runBlocking {
        store().tile(id)
        folder.root.listFiles()!!.single().writeBytes(byteArrayOf(0, 9, 1))
        asked.clear()
        assertNotNull(store().tile(id))
        assertEquals(2, asked.size)
    }
}
