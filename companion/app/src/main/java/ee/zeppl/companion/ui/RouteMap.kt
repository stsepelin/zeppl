package ee.zeppl.companion.ui

import android.annotation.SuppressLint
import android.content.Context
import android.location.Location
import android.view.View
import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.viewinterop.AndroidView
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.LifecycleEventObserver
import androidx.lifecycle.compose.LocalLifecycleOwner
import ee.zeppl.companion.R
import ee.zeppl.companion.map.Http
import ee.zeppl.companion.nav.LatLon
import ee.zeppl.companion.nav.Navigator
import ee.zeppl.companion.nav.PhoneLocation
import ee.zeppl.companion.nav.Progress
import ee.zeppl.companion.nav.Route
import okhttp3.OkHttpClient
import org.maplibre.android.MapLibre
import org.maplibre.android.camera.CameraPosition
import org.maplibre.android.camera.CameraUpdateFactory
import org.maplibre.android.geometry.LatLng
import org.maplibre.android.geometry.LatLngBounds
import org.maplibre.android.location.LocationComponentActivationOptions
import org.maplibre.android.location.LocationComponentOptions
import org.maplibre.android.location.OnCameraTrackingChangedListener
import org.maplibre.android.location.OnLocationCameraTransitionListener
import org.maplibre.android.location.modes.CameraMode
import org.maplibre.android.location.modes.RenderMode
import org.maplibre.android.maps.MapLibreMap
import org.maplibre.android.maps.MapLibreMapOptions
import org.maplibre.android.maps.MapView
import org.maplibre.android.maps.Style
import org.maplibre.android.module.http.HttpRequestUtil
import org.maplibre.android.style.layers.CircleLayer
import org.maplibre.android.style.layers.FillExtrusionLayer
import org.maplibre.android.style.layers.LineLayer
import org.maplibre.android.style.layers.Property
import org.maplibre.android.style.layers.PropertyFactory.circleColor
import org.maplibre.android.style.layers.PropertyFactory.circleRadius
import org.maplibre.android.style.layers.PropertyFactory.circleStrokeColor
import org.maplibre.android.style.layers.PropertyFactory.circleStrokeWidth
import org.maplibre.android.style.layers.PropertyFactory.fillExtrusionBase
import org.maplibre.android.style.layers.PropertyFactory.fillExtrusionHeight
import org.maplibre.android.style.layers.PropertyFactory.lineCap
import org.maplibre.android.style.layers.PropertyFactory.lineColor
import org.maplibre.android.style.layers.PropertyFactory.lineJoin
import org.maplibre.android.style.layers.PropertyFactory.lineWidth
import org.maplibre.android.style.layers.SymbolLayer
import org.maplibre.android.style.sources.GeoJsonSource
import org.maplibre.geojson.FeatureCollection
import org.maplibre.geojson.LineString
import org.maplibre.geojson.Point

/**
 * The moving map: the phone's position, the route and the destination. It follows
 * the rider while [following]; a drag by hand calls [onDragged].
 */
@Composable
fun RouteMap(
    following: Boolean,
    onDragged: () -> Unit,
    onLongPress: (LatLon) -> Unit,
    modifier: Modifier = Modifier,
) {
    val context = LocalContext.current
    val styleUrl = if (isSystemInDarkTheme()) STYLE_DARK else STYLE_LIGHT
    val dragged by rememberUpdatedState(onDragged)
    val pressed by rememberUpdatedState(onLongPress)
    val view = rememberMapView(context)
    var scene by remember { mutableStateOf<Scene?>(null) }

    LaunchedEffect(view, styleUrl) {
        scene = null
        view.getMapAsync { map ->
            map.setStyle(Style.Builder().fromUri(styleUrl)) { style ->
                scene = Scene(context, map, style, view) { dragged() }
            }
        }
    }
    DisposableEffect(view) {
        val listener = MapLibreMap.OnMapLongClickListener { p -> pressed(LatLon(p.latitude, p.longitude)); true }
        view.getMapAsync { it.addOnMapLongClickListener(listener) }
        onDispose { view.getMapAsync { it.removeOnMapLongClickListener(listener) } }
    }

    val phase = Navigator.phase
    val route = Navigator.route
    val riding = phase == Navigator.Phase.RIDING
    LaunchedEffect(scene, route) { scene?.showRoute(route) }
    LaunchedEffect(scene, Navigator.destination) { scene?.showDestination(Navigator.destination?.at) }
    LaunchedEffect(scene, phase, route) {
        if (phase == Navigator.Phase.PREVIEW && route != null) scene?.showWhole(route)
    }
    LaunchedEffect(scene, following, riding) { scene?.follow(following, riding) }
    LaunchedEffect(scene, PhoneLocation.last) { PhoneLocation.last?.let { scene?.moveTo(it) } }
    LaunchedEffect(scene, Navigator.progress) {
        if (riding && following) Navigator.progress?.let { scene?.zoomFor(it, PhoneLocation.last?.speed ?: 0f) }
    }
    LaunchedEffect(riding) { view.keepScreenOn = riding }

    AndroidView(factory = { view }, modifier = modifier)
}

private class Scene(
    context: Context,
    private val map: MapLibreMap,
    style: Style,
    private val view: View,
    onDragged: () -> Unit,
) {
    private val density = context.resources.displayMetrics.density
    private val line = GeoJsonSource("route")
    private val end = GeoJsonSource("destination")
    private val me = map.locationComponent
    private var zoom = 0.0

    init {
        style.addSource(line)
        style.addSource(end)
        // Tall buildings hide the road on a tilted map; their outlines are enough.
        style.layers.filterIsInstance<FillExtrusionLayer>().forEach {
            it.setProperties(fillExtrusionHeight(0f), fillExtrusionBase(0f))
        }
        val labels = style.layers.firstOrNull { it is SymbolLayer }?.id
        for ((id, color, width) in listOf(Triple("route-casing", 0xFF0B4A8F, 11f), Triple("route-line", 0xFF2196FF, 7f))) {
            val layer = LineLayer(id, "route").withProperties(
                lineColor(color.toInt()), lineWidth(width),
                lineCap(Property.LINE_CAP_ROUND), lineJoin(Property.LINE_JOIN_ROUND),
            )
            if (labels != null) style.addLayerBelow(layer, labels) else style.addLayer(layer)
        }
        style.addLayer(
            CircleLayer("destination", "destination").withProperties(
                circleColor(ORANGE), circleRadius(9f), circleStrokeColor(0xFFFFFFFF.toInt()), circleStrokeWidth(3f),
            ),
        )
        // Positions come from PhoneLocation, so the component needs no permission of its own.
        @SuppressLint("MissingPermission")
        fun startPuck() {
            me.activateLocationComponent(
                LocationComponentActivationOptions.builder(context, style)
                    .useDefaultLocationEngine(false)
                    .locationComponentOptions(
                        LocationComponentOptions.builder(context)
                            .foregroundDrawable(R.drawable.map_me).gpsDrawable(R.drawable.map_rider).accuracyColor(ORANGE)
                            .build(),
                    ).build(),
            )
            me.isLocationComponentEnabled = true
        }
        startPuck()
        PhoneLocation.last?.let {
            map.moveCamera(CameraUpdateFactory.newLatLngZoom(LatLng(it.latitude, it.longitude), START_ZOOM))
        }
        me.addOnCameraTrackingChangedListener(object : OnCameraTrackingChangedListener {
            override fun onCameraTrackingDismissed() = onDragged()
            override fun onCameraTrackingChanged(mode: Int) = Unit
        })
    }

    fun moveTo(location: Location) {
        me.forceLocationUpdate(location)
        // The first position after an empty map: moveCamera would end the tracking.
        if (me.cameraMode != CameraMode.NONE && map.cameraPosition.zoom < 5) me.zoomWhileTracking(START_ZOOM, 0L)
    }

    fun follow(on: Boolean, riding: Boolean) {
        me.renderMode = if (riding) RenderMode.GPS else RenderMode.NORMAL
        if (!on) {
            me.cameraMode = CameraMode.NONE
            return
        }
        zoom = 0.0
        me.setCameraMode(
            if (riding) CameraMode.TRACKING_GPS else CameraMode.TRACKING, 600L,
            if (riding) 16.5 else maxOf(map.cameraPosition.zoom, START_ZOOM), null, if (riding) 50.0 else 0.0,
            object : OnLocationCameraTransitionListener {
                // Riding, the rider sits low on the screen to leave room for the road
                // ahead. Ignored while the camera is still on its way.
                override fun onLocationCameraTransitionFinished(mode: Int) =
                    me.paddingWhileTracking(doubleArrayOf(0.0, if (riding) view.height * 0.35 else 0.0, 0.0, 0.0))

                override fun onLocationCameraTransitionCanceled(mode: Int) = Unit
            },
        )
    }

    /** Closer at a turn and in town, wider at speed. */
    fun zoomFor(p: Progress, speed: Float) {
        val wanted = when {
            p.turnMetres < 150 -> 17.8
            p.turnMetres < 350 -> 17.0
            speed > 25 -> 15.2
            speed > 15 -> 15.9
            else -> 16.5
        }
        if (wanted == zoom) return
        zoom = wanted
        me.zoomWhileTracking(wanted, 1200L)
    }

    fun showRoute(route: Route?) = if (route == null) {
        line.setGeoJson(FeatureCollection.fromFeatures(emptyList()))
    } else {
        line.setGeoJson(LineString.fromLngLats(route.points.map { Point.fromLngLat(it.lon, it.lat) }))
    }

    fun showDestination(at: LatLon?) = if (at == null) {
        end.setGeoJson(FeatureCollection.fromFeatures(emptyList()))
    } else {
        end.setGeoJson(Point.fromLngLat(at.lon, at.lat))
    }

    fun showWhole(route: Route) {
        val bounds = LatLngBounds.Builder().includes(route.points.map { LatLng(it.lat, it.lon) }).build()
        fun px(dp: Int) = (dp * density).toInt()
        map.moveCamera(CameraUpdateFactory.newCameraPosition(CameraPosition.Builder(map.cameraPosition).tilt(0.0).bearing(0.0).padding(0.0, 0.0, 0.0, 0.0).build()))
        map.animateCamera(CameraUpdateFactory.newLatLngBounds(bounds, px(48), px(110), px(48), px(230)), 800)
    }
}

@Composable
private fun rememberMapView(context: Context): MapView {
    val view = remember {
        MapLibre.getInstance(context)
        // The library's own User-Agent names the app and the phone.
        HttpRequestUtil.setOkHttpClient(
            OkHttpClient.Builder().addNetworkInterceptor { chain ->
                chain.proceed(chain.request().newBuilder().header("User-Agent", Http.USER_AGENT).build())
            }.build(),
        )
        // A texture moves with the page when tabs cross-fade; the default surface doesn't.
        // MapScreen shows the attribution itself, clear of its cards.
        MapView(
            context,
            MapLibreMapOptions.createFromAttributes(context)
                .textureMode(true).logoEnabled(false).attributionEnabled(false).compassEnabled(false),
        ).apply { onCreate(null) }
    }
    // Opening a place from another app gives this page a new lifecycle but keeps its
    // view, so only leaving the page may destroy the map.
    val lifecycle = LocalLifecycleOwner.current.lifecycle
    DisposableEffect(view) { onDispose { view.onDestroy() } }
    DisposableEffect(lifecycle, view) {
        var state = Lifecycle.State.CREATED
        fun move(to: Lifecycle.State) {
            if (to.isAtLeast(Lifecycle.State.STARTED) && !state.isAtLeast(Lifecycle.State.STARTED)) view.onStart()
            if (to == Lifecycle.State.RESUMED && state != Lifecycle.State.RESUMED) view.onResume()
            if (to != Lifecycle.State.RESUMED && state == Lifecycle.State.RESUMED) view.onPause()
            if (!to.isAtLeast(Lifecycle.State.STARTED) && state.isAtLeast(Lifecycle.State.STARTED)) view.onStop()
            state = to
        }
        val observer = LifecycleEventObserver { _, event -> move(event.targetState) }
        lifecycle.addObserver(observer)
        onDispose {
            lifecycle.removeObserver(observer)
            move(Lifecycle.State.CREATED)
        }
    }
    return view
}

private const val ORANGE = 0xFFFF6600.toInt()
private const val START_ZOOM = 14.5
private const val STYLE_LIGHT = "https://tiles.openfreemap.org/styles/liberty"
private const val STYLE_DARK = "https://tiles.openfreemap.org/styles/dark"
