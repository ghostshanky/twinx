import java.net.Socket
import java.io.DataInputStream
import java.io.DataOutputStream
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import com.twinx.core.network.SecureChannel

class TcpClient(val host: String, val password: String) {
    @Volatile
    private var running = false
    private val executor = Executors.newSingleThreadExecutor()

    fun start() {
        running = true
        executor.submit { connectionLoop() }
    }

    fun stop() {
        running = false
        executor.shutdown()
        executor.awaitTermination(3, TimeUnit.SECONDS)
    }

    private fun connectionLoop() {
        var backoff = 1000L
        while (running) {
            try {
                val socket = Socket(host, 45679)
                socket.soTimeout = 0
                val channel = SecureChannel(socket, password)
                val ok = channel.runAuthentication()
                if (!ok) {
                    socket.close()
                    Thread.sleep(2000)
                    continue
                }

                // Authenticated, now enter main read loop
                // For now we just keep the connection alive; higher-level
                // message handling will be implemented later.
                while (running && !socket.isClosed) {
                    Thread.sleep(1000)
                }

                socket.close()
                backoff = 1000L
            } catch (e: Exception) {
                e.printStackTrace()
                try { Thread.sleep(backoff) } catch (_: InterruptedException) {}
                backoff = (backoff * 2).coerceAtMost(30000L)
            }
        }
    }
}
