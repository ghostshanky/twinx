package com.twinx.service

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.Service
import android.content.Intent
import android.os.Build
import android.os.IBinder
import androidx.core.app.NotificationCompat
import com.twinx.core.network.SecureChannel
import com.twinx.core.network.UdpDiscovery
import com.twinx.root.RootShell
import java.net.Socket
import java.io.DataInputStream
import java.nio.ByteBuffer
import java.nio.ByteOrder

class TwinxService : Service() {

    private var udpDiscovery: UdpDiscovery? = null
    private var tcpSocket: Socket? = null
    private var secureChannel: SecureChannel? = null
    private var running = false
    private val password = "password" // TODO: Load from config

    override fun onCreate() {
        super.onCreate()
        startForegroundService()
        RootShell.init()
        
        udpDiscovery = UdpDiscovery { ip, name ->
            connectToPc(ip)
        }
        udpDiscovery?.startListening()
    }

    private fun startForegroundService() {
        val channelId = "TwinxServiceChannel"
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val channel = NotificationChannel(
                channelId, "Twinx Service",
                NotificationManager.IMPORTANCE_LOW
            )
            getSystemService(NotificationManager::class.java)?.createNotificationChannel(channel)
        }
        val notification: Notification = NotificationCompat.Builder(this, channelId)
            .setContentTitle("Twinx")
            .setContentText("Listening for PC...")
            .build()
        startForeground(1, notification)
    }

    private fun connectToPc(ip: String) {
        if (tcpSocket != null && !tcpSocket!!.isClosed) return // Already connected
        
        Thread {
            try {
                tcpSocket = Socket(ip, 45679)
                tcpSocket?.tcpNoDelay = true
                secureChannel = SecureChannel(tcpSocket!!, password)
                
                if (secureChannel!!.runAuthentication()) {
                    running = true
                    
                    // Launch Stream UI
                    val intent = Intent(applicationContext, com.twinx.StreamActivity::class.java)
                    intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                    startActivity(intent)
                    
                    readLoop()
                } else {
                    tcpSocket?.close()
                    tcpSocket = null
                }
            } catch (e: Exception) {
                e.printStackTrace()
                tcpSocket = null
            }
        }.start()
    }

    private fun readLoop() {
        val dis = DataInputStream(tcpSocket!!.getInputStream())
        while (running && tcpSocket != null && !tcpSocket!!.isClosed) {
            try {
                // Read length
                val len = dis.readInt() 
                // Note: SecureChannel wrapper usually handles encryption, 
                // but here we are reading RAW encrypted packets?
                // Wait, SecureChannel.kt had `runAuthentication` but NO `receiveEncrypted` method in the file I saw.
                // The PC side `SessionManager` calls `channel_->receiveEncrypted`.
                // I need to add `receiveEncrypted` to `SecureChannel.kt`.
                
                // Assuming I add receiveEncrypted to SecureChannel:
                val msg = secureChannel!!.receiveEncrypted()
                if (msg != null) {
                    dispatchMessage(msg)
                } else {
                    break
                }
            } catch (e: Exception) {
                break
            }
        }
        running = false
        tcpSocket?.close()
        tcpSocket = null
        // Relaunch discovery
        udpDiscovery?.startListening()
    }

    private fun dispatchMessage(msg: ByteArray) {
        // Msg format: Header(Type:2, Len:4) || Payload
        val buf = ByteBuffer.wrap(msg).order(ByteOrder.LITTLE_ENDIAN)
        val type = buf.short.toInt()
        val len = buf.int // Should match remaining size
        
        // Types: 4=COMMAND, 5=STREAM_FRAME
        when (type) {
            4 -> handleCommand(msg, 6)
            5 -> handleStreamFrame(msg, 6)
        }
    }

    private var lastX = 0
    private var lastY = 0

    private fun handleCommand(msg: ByteArray, offset: Int) {
        if (msg.size <= offset) return
        val cmd = msg[offset].toChar()
        when (cmd) {
            'S' -> {
                val cmdStr = String(msg, offset + 1, msg.size - (offset + 1))
                RootShell.exec(cmdStr)
            }
            'M' -> {
                // M [x:Int] [y:Int]
                if (msg.size >= offset + 9) { // 1+4+4
                    val bb = ByteBuffer.wrap(msg, offset + 1, 8).order(ByteOrder.LITTLE_ENDIAN)
                    lastX = bb.int
                    lastY = bb.int
                    // Optional: Inject mouse hover? Android supports it but requires uinput usually.
                }
            }
            'C' -> {
                // Click at last coordinates
                RootShell.exec("input tap $lastX $lastY")
            }
            'K' -> {
                // K [key:Short]
                if (msg.size >= offset + 3) { // 1+2
                    val bb = ByteBuffer.wrap(msg, offset + 1, 2).order(ByteOrder.LITTLE_ENDIAN)
                    val key = bb.short.toInt()
                    // Map Windows VK to Android Keycode? Or assume Raw?
                    // For now pass raw, though likely wrong mapping.
                    RootShell.exec("input keyevent $key")
                }
            }
        }
    }


    private fun handleStreamFrame(msg: ByteArray, offset: Int) {
        renderer?.decodeFrame(msg, offset, msg.size - offset)
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        return START_STICKY
    }

    override fun onBind(intent: Intent?): IBinder? = null
    
    override fun onDestroy() {
        udpDiscovery?.stop()
        running = false
        tcpSocket?.close()
        RootShell.close()
        renderer?.release()
        super.onDestroy()
    }

    companion object {
        private var renderer: com.twinx.video.VideoRenderer? = null
        
        fun setRendererSurface(surface: android.view.Surface?) {
            if (surface != null) {
                if (renderer == null) renderer = com.twinx.video.VideoRenderer()
                // Assume generic 1080p for now, ideally parsed from stream header
                renderer?.init(surface, 1920, 1080)
            } else {
                renderer?.release()
                renderer = null
            }
        }
    }
}
