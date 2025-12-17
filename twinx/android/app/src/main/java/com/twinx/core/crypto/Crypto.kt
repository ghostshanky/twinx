object Crypto {
    fun deriveKey(password: String, salt: ByteArray): ByteArray {
        val factory = javax.crypto.SecretKeyFactory.getInstance("PBKDF2WithHmacSHA256")
        val spec = javax.crypto.spec.PBEKeySpec(
            password.toCharArray(),
            salt,
            100000,
            256
        )
        return factory.generateSecret(spec).encoded
    }
}
