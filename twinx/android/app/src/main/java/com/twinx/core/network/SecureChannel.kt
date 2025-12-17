import java.net.Socket
import java.io.DataInputStream
import java.io.DataOutputStream
import java.security.SecureRandom
import javax.crypto.Cipher
import javax.crypto.spec.GCMParameterSpec

class SecureChannel(
    private val socket: Socket,
    private val password: String
) {
    private lateinit var key: ByteArray
    private val dis = DataInputStream(socket.getInputStream())
    private val dos = DataOutputStream(socket.getOutputStream())

    /**
     * Run the client-side challenge/response authentication.
     * Protocol (server is PC):
     * 1) Server -> sends salt (uint32 length + bytes)
     * 2) Client -> sends challenge (uint32 length + bytes)
     * 3) Server -> sends encrypted response (IV||cipher||tag) length-prefixed
     * 4) Client -> decrypts and verifies, sends 1 byte result (1 = ok)
     */
    fun runAuthentication(): Boolean {
        // read salt
        val saltLen = dis.readInt()
        if (saltLen <= 0 || saltLen > 1024) return false
        val salt = ByteArray(saltLen)
        dis.readFully(salt)

        key = Crypto.deriveKey(password, salt)

        // generate random challenge
        val rnd = SecureRandom()
        val challenge = ByteArray(32)
        rnd.nextBytes(challenge)

        // send challenge
        dos.writeInt(challenge.size)
        dos.write(challenge)
        dos.flush()

        // receive encrypted response
        val respLen = dis.readInt()
        if (respLen <= 0 || respLen > 10 * 1024 * 1024) return false
        val resp = ByteArray(respLen)
        dis.readFully(resp)

        val plain = decryptGcm(key, resp) ?: return false
        val ok = plain.contentEquals(challenge)

        // send result byte
        dos.writeByte(if (ok) 1 else 0)
        dos.flush()
        return ok
    }


    fun sendEncrypted(data: ByteArray) {
        val encrypted = encryptGcm(key, data) ?: return
        dos.writeInt(encrypted.size)
        dos.write(encrypted)
        dos.flush()
    }

    fun receiveEncrypted(): ByteArray? {
        return try {
            val len = dis.readInt()
            if (len <= 0 || len > 10 * 1024 * 1024) return null
            val buf = ByteArray(len)
            dis.readFully(buf)
            decryptGcm(key, buf)
        } catch (e: Exception) {
            null
        }
    }

    private fun encryptGcm(key: ByteArray, plain: ByteArray): ByteArray? {
        try {
            val cipher = Cipher.getInstance("AES/GCM/NoPadding")
            val iv = ByteArray(12)
            SecureRandom().nextBytes(iv)
            val gcmSpec = GCMParameterSpec(16 * 8, iv)
            val secretKey = javax.crypto.spec.SecretKeySpec(key, "AES")
            cipher.init(Cipher.ENCRYPT_MODE, secretKey, gcmSpec)
            
            val cipherTextWithTag = cipher.doFinal(plain)
            // Output: IV || Ciphertext || Tag (Java provides Ciphertext||Tag)
            val output = ByteArray(iv.size + cipherTextWithTag.size)
            System.arraycopy(iv, 0, output, 0, iv.size)
            System.arraycopy(cipherTextWithTag, 0, output, iv.size, cipherTextWithTag.size)
            return output
        } catch (e: Exception) {
            e.printStackTrace()
            return null
        }
    }

    private fun decryptGcm(key: ByteArray, data: ByteArray): ByteArray? {

        // format: IV(12) || ciphertext || tag(16)
        if (data.size <= 12 + 16) return null
        val iv = data.copyOfRange(0, 12)
        val tagLen = 16
        val cipherOnly = data.copyOfRange(12, data.size - tagLen)
        val tag = data.copyOfRange(data.size - tagLen, data.size)

        try {
            val cipher = Cipher.getInstance("AES/GCM/NoPadding")
            val gcmSpec = GCMParameterSpec(tagLen * 8, iv)
            val secretKey = javax.crypto.spec.SecretKeySpec(key, "AES")
            cipher.init(Cipher.DECRYPT_MODE, secretKey, gcmSpec)
            // provide ciphertext+tag together; some providers expect tag appended
            val combined = ByteArray(cipherOnly.size + tag.size)
            System.arraycopy(cipherOnly, 0, combined, 0, cipherOnly.size)
            System.arraycopy(tag, 0, combined, cipherOnly.size, tag.size)
            return cipher.doFinal(combined)
        } catch (e: Exception) {
            e.printStackTrace()
            return null
        }
    }
}
