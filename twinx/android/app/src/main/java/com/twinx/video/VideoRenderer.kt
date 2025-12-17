package com.twinx.video

import android.media.MediaCodec
import android.media.MediaFormat
import android.view.Surface
import java.nio.ByteBuffer

class VideoRenderer {
    private var codec: MediaCodec? = null
    private var configured = false

    fun init(surface: Surface, width: Int, height: Int) {
        try {
            if (configured) {
                codec?.stop()
                codec?.release()
            }
            
            val format = MediaFormat.createVideoFormat(MediaFormat.MIMETYPE_VIDEO_AVC, width, height)
            // Basic H.264 config
            format.setInteger(MediaFormat.KEY_ROTATION, 0)
            
            codec = MediaCodec.createDecoderByType(MediaFormat.MIMETYPE_VIDEO_AVC)
            codec?.configure(format, surface, null, 0)
            codec?.start()
            configured = true
        } catch (e: Exception) {
            e.printStackTrace()
            configured = false
        }
    }

    fun decodeFrame(data: ByteArray, offset: Int, length: Int) {
        if (!configured || codec == null) return
        try {
            val index = codec!!.dequeueInputBuffer(10000)
            if (index >= 0) {
                val buffer = codec!!.getInputBuffer(index)
                buffer?.clear()
                buffer?.put(data, offset, length)
                codec!!.queueInputBuffer(index, 0, length, System.currentTimeMillis() * 1000, 0)
            }
            
            val info = MediaCodec.BufferInfo()
            var outputIndex = codec!!.dequeueOutputBuffer(info, 10000)
            while (outputIndex >= 0) {
                codec!!.releaseOutputBuffer(outputIndex, true) // True = render to surface
                outputIndex = codec!!.dequeueOutputBuffer(info, 0)
            }
        } catch (e: Exception) {
            e.printStackTrace()
        }
    }

    fun release() {
        try {
            codec?.stop()
            codec?.release()
        } catch (e: Exception) {}
        codec = null
        configured = false
    }
}
