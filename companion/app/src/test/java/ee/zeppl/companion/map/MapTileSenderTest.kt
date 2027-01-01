package ee.zeppl.companion.map

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.cancel
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.util.concurrent.CountDownLatch
import java.util.concurrent.LinkedBlockingQueue
import java.util.concurrent.TimeUnit

@RunWith(RobolectricTestRunner::class)
class MapTileSenderTest {

    @get:Rule val folder = TemporaryFolder()

    private val scope = CoroutineScope(Dispatchers.IO)
    private val sent = LinkedBlockingQueue<TileId>()
    private val asked = LinkedBlockingQueue<String>()
    private val slow = CountDownLatch(1)
    private val near = TileId(37268, 19234)
    private val far = TileId(37268 + 400, 19234)

    private fun fetch(url: String): ByteArray {
        if (url.endsWith("/planet")) return """{"tiles":["https://t/{z}/{x}/{y}"]}""".toByteArray()
        asked += url
        if (url.endsWith("/${far.x / 4}/${far.y / 4}")) slow.await(5, TimeUnit.SECONDS)
        return ByteArray(0)
    }

    private val sender by lazy { MapTileSender(scope, MapTileStore(folder.root, ::fetch), { 244 }) { frames ->
        val b = ByteBuffer.wrap(frames.first()).order(ByteOrder.LITTLE_ENDIAN)
        sent += TileId(b.getInt(4), b.getInt(8))
    } }

    @After fun stop() {
        slow.countDown()
        scope.cancel()
    }

    @Test fun `a stored tile does not wait for a slow download`() {
        sender.request(listOf(near))
        assertEquals(near, sent.poll(5, TimeUnit.SECONDS))
        sender.request(listOf(far, near))
        assertEquals(near, sent.poll(2, TimeUnit.SECONDS))
        slow.countDown()
        assertEquals(far, sent.poll(5, TimeUnit.SECONDS))
    }

    @Test fun `a tile for a lost link is not sent to the next one`() {
        sender.request(listOf(far))
        while (asked.poll(5, TimeUnit.SECONDS)?.endsWith("/${far.x / 4}/${far.y / 4}") == false) Unit
        sender.onLinkDown()
        slow.countDown()
        assertNull(sent.poll(1, TimeUnit.SECONDS))
    }

    @Test fun `nothing outside the world is fetched`() {
        sender.request(listOf(TileId(0, 0)))
        assertEquals(TileId(0, 0), sent.poll(5, TimeUnit.SECONDS))
        val urls = List(15) { asked.poll(5, TimeUnit.SECONDS)!! }
        assertNull(asked.poll(300, TimeUnit.MILLISECONDS))
        assertTrue(urls.none { "-" in it })
        assertTrue(urls.any { it.endsWith("/16383/0") })
    }
}
