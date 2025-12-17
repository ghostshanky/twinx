package com.twinx.core.network

import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import org.json.JSONObject

class UdpDiscovery(private val onDeviceFound: (String, String) -> Unit) {
    private var running = false
    private var socket: DatagramSocket? = null

    fun startListening() {
        if (running) return
        running = true
        Thread {
            try {
                // Listen on 45678
                socket = DatagramSocket(45678)
                socket?.broadcast = true
                val buf = ByteArray(1024)
                
                while (running) {
                    val packet = DatagramPacket(buf, buf.size)
                    try {
                        socket?.receive(packet) // Blocks
                        val msg = String(packet.data, 0, packet.length)
                        val json = JSONObject(msg)
                        if (json.optString("type") == "DISCOVER" &&
                            json.optString("deviceName") == "Twinx-PC") {
                            onDeviceFound(packet.address.hostAddress, "Twinx-PC")
                        }
                    } catch (e: Exception) {
                        // ignore timeout or parse error
                    }
                }
            } catch (e: Exception) {
                e.printStackTrace()
            } finally {
                socket?.close()
                running = false
            }
        }.start()
    }
    
    fun stop() {
        running = false
        socket?.close()
    }
}
