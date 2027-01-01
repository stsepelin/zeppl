package ee.zeppl.companion.nav

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioFocusRequest
import android.media.AudioManager
import android.speech.tts.TextToSpeech
import android.speech.tts.UtteranceProgressListener
import java.util.Locale

/** Speaks turns through the phone's audio, so through a helmet headset if one is on. */
class Voice(context: Context, private val locale: Locale) {
    private val audio = context.getSystemService(Context.AUDIO_SERVICE) as AudioManager
    private val attributes = AudioAttributes.Builder()
        .setUsage(AudioAttributes.USAGE_ASSISTANCE_NAVIGATION_GUIDANCE)
        .setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build()
    // Music goes quiet for the sentence instead of stopping.
    private val focus = AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN_TRANSIENT_MAY_DUCK)
        .setAudioAttributes(attributes).build()

    private var ready = false
    private var waiting: String? = null
    private val tts: TextToSpeech = TextToSpeech(context.applicationContext) { status ->
        ready = status == TextToSpeech.SUCCESS
        if (ready) setUp()
    }

    private fun setUp() {
        tts.language = locale
        tts.setAudioAttributes(attributes)
        tts.setOnUtteranceProgressListener(object : UtteranceProgressListener() {
            override fun onStart(id: String?) = Unit
            override fun onDone(id: String?) = release()
            @Deprecated("Deprecated in Java")
            override fun onError(id: String?) = release()
            override fun onStop(id: String?, interrupted: Boolean) = release()
        })
        waiting?.let(::say)
        waiting = null
    }

    fun say(text: String) {
        if (!ready) {
            waiting = text
            return
        }
        audio.requestAudioFocus(focus)
        tts.speak(text, TextToSpeech.QUEUE_FLUSH, null, "turn")
    }

    fun close() {
        tts.shutdown()
        release()
    }

    private fun release() {
        audio.abandonAudioFocusRequest(focus)
    }
}
