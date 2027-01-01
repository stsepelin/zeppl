package ee.zeppl.companion.ui

import androidx.activity.compose.BackHandler
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.VolumeOff
import androidx.compose.material.icons.automirrored.filled.VolumeUp
import androidx.compose.material.icons.filled.Close
import androidx.compose.material.icons.filled.Flag
import androidx.compose.material.icons.filled.History
import androidx.compose.material.icons.filled.MyLocation
import androidx.compose.material.icons.filled.Place
import androidx.compose.material.icons.filled.RoundaboutRight
import androidx.compose.material.icons.filled.Search
import androidx.compose.material.icons.filled.Straight
import androidx.compose.material.icons.filled.TurnLeft
import androidx.compose.material.icons.filled.TurnRight
import androidx.compose.material.icons.filled.TurnSharpLeft
import androidx.compose.material.icons.filled.TurnSharpRight
import androidx.compose.material.icons.filled.TurnSlightLeft
import androidx.compose.material.icons.filled.TurnSlightRight
import androidx.compose.material.icons.filled.UTurnLeft
import androidx.compose.material.icons.filled.UTurnRight
import androidx.compose.material3.Button
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.SmallFloatingActionButton
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextField
import androidx.compose.material3.TextFieldDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.LifecycleStartEffect
import ee.zeppl.companion.ble.LocationAccess
import ee.zeppl.companion.nav.LatLon
import ee.zeppl.companion.nav.Maneuver
import ee.zeppl.companion.nav.Navigator
import ee.zeppl.companion.nav.PhoneLocation
import ee.zeppl.companion.nav.Place
import ee.zeppl.companion.nav.PlaceSearch
import ee.zeppl.companion.nav.Progress
import ee.zeppl.companion.nav.RecentPlaces
import ee.zeppl.companion.nav.SharedPlace
import ee.zeppl.companion.nav.distance
import ee.zeppl.companion.nav.formatDistance
import ee.zeppl.companion.nav.usesMiles
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.time.LocalTime
import java.time.format.DateTimeFormatter
import java.time.format.FormatStyle
import java.util.Locale

/** A place another app handed over, waiting for the map screen to open it. */
object MapRequest {
    var text by mutableStateOf<String?>(null)
}

private val search = PlaceSearch()
private val noFix: (android.location.Location) -> Unit = {}

/** Find a place, see the way there, and ride it. */
@Composable
fun MapScreen() {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val focus = LocalFocusManager.current
    var following by rememberSaveable { mutableStateOf(true) }
    var query by rememberSaveable { mutableStateOf("") }
    var searching by remember { mutableStateOf(false) }

    fun choose(place: Place) {
        focus.clearFocus()
        searching = false
        query = ""
        following = false
        RecentPlaces.add(context, place)
        Navigator.preview(place)
    }

    fun choose(at: LatLon, name: String?) {
        scope.launch {
            val found = withContext(Dispatchers.IO) { runCatching { search.at(at) }.getOrNull() }
            val spot = String.format(Locale.ROOT, "%.5f, %.5f", at.lat, at.lon)
            choose(Place(name ?: found?.name ?: spot, found?.detail ?: spot, at))
        }
    }

    LifecycleStartEffect(LocationAccess.granted) {
        LocationAccess.refresh(context)
        PhoneLocation.add(context, noFix)
        if (PhoneLocation.last == null) PhoneLocation.rough(context)
        onStopOrDispose { PhoneLocation.remove(noFix) }
    }
    LaunchedEffect(MapRequest.text) {
        val text = MapRequest.text ?: return@LaunchedEffect
        val found = withContext(Dispatchers.IO) { runCatching { SharedPlace().read(text) }.getOrNull() }
        when (found) {
            is SharedPlace.Spot -> choose(found.at, found.name)
            is SharedPlace.Query -> {
                query = found.text
                searching = true
            }
            null -> Unit
        }
        MapRequest.text = null
    }
    val phase = Navigator.phase
    LaunchedEffect(phase) {
        if (phase == Navigator.Phase.RIDING || phase == Navigator.Phase.IDLE) following = true
    }
    BackHandler(searching || phase == Navigator.Phase.PREVIEW || phase == Navigator.Phase.FINDING) {
        if (searching) {
            focus.clearFocus()
            searching = false
        } else {
            Navigator.stop()
        }
    }

    Box(Modifier.fillMaxSize()) {
        RouteMap(
            following = following,
            onDragged = { following = false },
            onLongPress = { if (Navigator.phase != Navigator.Phase.RIDING) choose(it, null) },
            modifier = Modifier.fillMaxSize(),
        )
        Column(
            Modifier.align(Alignment.TopCenter).widthIn(max = CONTENT_MAX_WIDTH).fillMaxWidth().padding(12.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            when (phase) {
                Navigator.Phase.RIDING, Navigator.Phase.ARRIVED -> Navigator.progress?.let { TurnCard(it) }
                else -> {
                    SearchField(query, { query = it; searching = true }, { searching = true }) {
                        query = ""
                        searching = false
                        focus.clearFocus()
                    }
                    if (searching) SearchResults(query, ::choose)
                }
            }
        }
        Column(
            Modifier.align(Alignment.BottomCenter).widthIn(max = CONTENT_MAX_WIDTH).fillMaxWidth().padding(12.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            if (!following && phase != Navigator.Phase.PREVIEW && phase != Navigator.Phase.FINDING) {
                SmallFloatingActionButton({ following = true }, Modifier.align(Alignment.End)) {
                    Icon(Icons.Filled.MyLocation, contentDescription = "Follow my position")
                }
            }
            when {
                phase == Navigator.Phase.FINDING || phase == Navigator.Phase.PREVIEW -> PreviewCard()
                phase == Navigator.Phase.RIDING -> Navigator.progress?.let { RideCard(it) }
                !LocationAccess.granted && !searching -> LocationCard()
            }
            Text(
                "© OpenStreetMap, OpenMapTiles, OpenFreeMap. Routes: Valhalla by FOSSGIS. Search: Photon",
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.7f),
            )
        }
    }
}

@Composable
private fun MapCard(
    color: Color = MaterialTheme.colorScheme.surfaceContainerHigh,
    content: @Composable () -> Unit,
) {
    Surface(Modifier.fillMaxWidth(), RoundedCornerShape(24.dp), color, shadowElevation = 6.dp, content = content)
}

@Composable
private fun SearchField(query: String, onChange: (String) -> Unit, onFocus: () -> Unit, onClear: () -> Unit) = MapCard {
    TextField(
        query, onChange,
        Modifier.fillMaxWidth().onFocusChanged { if (it.isFocused) onFocus() },
        placeholder = { Text("Where to?") },
        leadingIcon = { Icon(Icons.Filled.Search, contentDescription = null) },
        trailingIcon = {
            if (query.isNotEmpty()) {
                IconButton(onClear) { Icon(Icons.Filled.Close, contentDescription = "Clear") }
            }
        },
        singleLine = true,
        keyboardOptions = KeyboardOptions(imeAction = ImeAction.Search),
        colors = TextFieldDefaults.colors(
            focusedContainerColor = Color.Transparent,
            unfocusedContainerColor = Color.Transparent,
            focusedIndicatorColor = Color.Transparent,
            unfocusedIndicatorColor = Color.Transparent,
        ),
    )
}

@Composable
private fun SearchResults(query: String, onChoose: (Place) -> Unit) {
    val context = LocalContext.current
    val text = query.trim()
    val here = PhoneLocation.last?.let { LatLon(it.latitude, it.longitude) }
    var places by remember { mutableStateOf<List<Place>?>(null) }
    var busy by remember { mutableStateOf(false) }
    var failed by remember { mutableStateOf(false) }
    LaunchedEffect(text) {
        failed = false
        busy = text.length >= 3
        if (!busy) {
            places = null
            return@LaunchedEffect
        }
        delay(400) // one search per pause in typing, not per letter
        try {
            places = withContext(Dispatchers.IO) { search.find(text, here) }
        } catch (e: CancellationException) {
            throw e
        } catch (_: Exception) {
            failed = true
        }
        busy = false
    }
    val recent = remember { RecentPlaces.all(context) }
    val shown = places ?: recent
    if (shown.isEmpty() && !busy && !failed && places == null) return
    MapCard {
        Column {
            if (busy) LinearProgressIndicator(Modifier.fillMaxWidth())
            if (failed) Message("Search needs an internet connection.")
            if (!busy && !failed && places?.isEmpty() == true) Message("Nothing found.")
            LazyColumn(Modifier.heightIn(max = 420.dp)) {
                items(shown) { place ->
                    PlaceRow(place, if (places == null) Icons.Filled.History else Icons.Filled.Place, here) { onChoose(place) }
                }
            }
        }
    }
}

@Composable
private fun Message(text: String) = Text(text, Modifier.padding(20.dp), style = MaterialTheme.typography.bodyMedium)

@Composable
private fun PlaceRow(place: Place, icon: ImageVector, here: LatLon?, onClick: () -> Unit) {
    Row(
        Modifier.fillMaxWidth().clickable(onClick = onClick).padding(horizontal = 16.dp, vertical = 12.dp),
        horizontalArrangement = Arrangement.spacedBy(14.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Icon(icon, contentDescription = null, tint = MaterialTheme.colorScheme.onSurfaceVariant)
        Column(Modifier.weight(1f)) {
            Text(place.name, style = MaterialTheme.typography.bodyLarge, maxLines = 1, overflow = TextOverflow.Ellipsis)
            if (place.detail.isNotEmpty()) {
                Text(
                    place.detail, style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant, maxLines = 1, overflow = TextOverflow.Ellipsis,
                )
            }
        }
        if (here != null) {
            Text(
                formatDistance(distance(here, place.at), miles()), style = MaterialTheme.typography.labelMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
    }
}

@Composable
private fun PreviewCard() = MapCard {
    val context = LocalContext.current
    val route = Navigator.route
    Column(Modifier.padding(20.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        Row(verticalAlignment = Alignment.Top) {
            Column(Modifier.weight(1f)) {
                Text(
                    Navigator.destination?.name.orEmpty(), style = MaterialTheme.typography.titleLarge,
                    maxLines = 2, overflow = TextOverflow.Ellipsis,
                )
                Text(
                    Navigator.destination?.detail.orEmpty(), style = MaterialTheme.typography.bodyMedium,
                    color = MaterialTheme.colorScheme.onSurfaceVariant, maxLines = 1, overflow = TextOverflow.Ellipsis,
                )
            }
            IconButton(Navigator::stop) { Icon(Icons.Filled.Close, contentDescription = "Close") }
        }
        val error = Navigator.error
        when {
            route != null -> {
                Text(
                    "${duration(route.duration)}, ${formatDistance(route.length, miles())}",
                    style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.primary,
                )
                Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                    Button({ Navigator.start(context) }, Modifier.weight(1f)) { Text("Start") }
                    if (AppPrefs.developerMode) {
                        OutlinedButton({ Navigator.start(context, pretend = true) }) { Text("Demo ride") }
                    }
                }
            }
            error != null -> {
                Text(error, style = MaterialTheme.typography.bodyMedium)
                OutlinedButton(Navigator::retry) { Text("Try again") }
            }
            else -> LinearProgressIndicator(Modifier.fillMaxWidth())
        }
    }
}

@Composable
private fun TurnCard(p: Progress) = MapCard(MaterialTheme.colorScheme.primaryContainer) {
    Row(
        Modifier.padding(horizontal = 20.dp, vertical = 14.dp),
        horizontalArrangement = Arrangement.spacedBy(16.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        val arrived = Navigator.phase == Navigator.Phase.ARRIVED
        if (!Navigator.rerouting) {
            Icon(icon(p.step.maneuver), contentDescription = null, modifier = Modifier.size(52.dp))
        }
        Column {
            Text(
                when {
                    arrived -> "You have arrived"
                    Navigator.rerouting -> "Finding a new route"
                    else -> formatDistance(p.turnMetres, miles())
                },
                style = MaterialTheme.typography.headlineMedium,
            )
            val exit = if (p.step.exit > 0) "Exit ${p.step.exit}" else ""
            val text = listOf(exit, p.step.street).filter(String::isNotEmpty).joinToString(", ")
            if (!Navigator.rerouting && !arrived && text.isNotEmpty()) {
                Text(text, style = MaterialTheme.typography.titleMedium, maxLines = 1, overflow = TextOverflow.Ellipsis)
            }
        }
    }
}

@Composable
private fun RideCard(p: Progress) = MapCard {
    Row(Modifier.padding(start = 20.dp, end = 8.dp, top = 10.dp, bottom = 10.dp), verticalAlignment = Alignment.CenterVertically) {
        Column(Modifier.weight(1f)) {
            Text(duration(p.leftSeconds), style = MaterialTheme.typography.titleLarge)
            val eta = LocalTime.now().plusSeconds(p.leftSeconds.toLong())
                .format(DateTimeFormatter.ofLocalizedTime(FormatStyle.SHORT))
            Text(
                "${formatDistance(p.leftMetres, miles())}, arriving $eta", style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
        IconButton({ Navigator.voiceOn = !Navigator.voiceOn }) {
            Icon(
                if (Navigator.voiceOn) Icons.AutoMirrored.Filled.VolumeUp else Icons.AutoMirrored.Filled.VolumeOff,
                contentDescription = if (Navigator.voiceOn) "Mute the voice" else "Turn the voice on",
            )
        }
        Button(Navigator::stop) { Text("Stop") }
    }
}

@Composable
private fun LocationCard() {
    val context = LocalContext.current
    val ask = rememberLauncherForActivityResult(ActivityResultContracts.RequestMultiplePermissions()) {
        LocationAccess.refresh(context)
        if (!LocationAccess.granted) context.startActivity(LocationAccess.settingsIntent(context))
    }
    MapCard {
        Column(Modifier.padding(20.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
            Text("Allow precise location to see where you are and get directions.")
            Button({ ask.launch(LocationAccess.PERMISSIONS) }, Modifier.fillMaxWidth()) { Text("Allow location") }
        }
    }
}

private fun icon(m: Maneuver) = when (m) {
    Maneuver.STRAIGHT -> Icons.Filled.Straight
    Maneuver.SLIGHT_RIGHT -> Icons.Filled.TurnSlightRight
    Maneuver.RIGHT -> Icons.Filled.TurnRight
    Maneuver.SHARP_RIGHT -> Icons.Filled.TurnSharpRight
    Maneuver.UTURN_RIGHT -> Icons.Filled.UTurnRight
    Maneuver.UTURN_LEFT -> Icons.Filled.UTurnLeft
    Maneuver.SHARP_LEFT -> Icons.Filled.TurnSharpLeft
    Maneuver.LEFT -> Icons.Filled.TurnLeft
    Maneuver.SLIGHT_LEFT -> Icons.Filled.TurnSlightLeft
    Maneuver.ROUNDABOUT -> Icons.Filled.RoundaboutRight
    Maneuver.ARRIVE -> Icons.Filled.Flag
}

@Composable
private fun miles(): Boolean {
    val context = LocalContext.current
    return remember { usesMiles(context) }
}

private fun duration(seconds: Double): String {
    val min = Math.round(seconds / 60)
    return if (min < 60) "$min min" else "${min / 60} h ${min % 60} min"
}
