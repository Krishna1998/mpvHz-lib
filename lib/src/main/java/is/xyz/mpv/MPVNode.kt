package `is`.xyz.mpv

sealed class MPVNode {
    data object None : MPVNode()

    class BooleanNode(@JvmField val value: Boolean) : MPVNode() {
        override fun equals(other: Any?): Boolean = other is BooleanNode && other.value == value
        override fun hashCode(): Int = value.hashCode()
        override fun toString(): String = value.toString()
    }

    class IntNode(@JvmField val value: Long) : MPVNode() {
        override fun equals(other: Any?): Boolean = other is IntNode && other.value == value
        override fun hashCode(): Int = value.hashCode()
        override fun toString(): String = value.toString()
    }

    class DoubleNode(@JvmField val value: Double) : MPVNode() {
        override fun equals(other: Any?): Boolean = other is DoubleNode && other.value == value
        override fun hashCode(): Int = value.hashCode()
        override fun toString(): String = value.toString()
    }

    class StringNode(@JvmField val value: String) : MPVNode() {
        override fun equals(other: Any?): Boolean = other is StringNode && other.value == value
        override fun hashCode(): Int = value.hashCode()
        override fun toString(): String = value
    }

    class ByteArrayNode(@JvmField val value: ByteArray) : MPVNode() {
        override fun equals(other: Any?): Boolean = other is ByteArrayNode && other.value.contentEquals(value)
        override fun hashCode(): Int = value.contentHashCode()
        override fun toString(): String = "ByteArray(${value.size})"
    }

    class ArrayNode(@JvmField val value: Array<MPVNode>) : MPVNode() {
        override fun equals(other: Any?): Boolean = other is ArrayNode && other.value.contentEquals(value)
        override fun hashCode(): Int = value.contentHashCode()
        override fun toString(): String = toJson()
    }

    class MapNode(@JvmField val value: Map<String, MPVNode>) : MPVNode() {
        override fun equals(other: Any?): Boolean = other is MapNode && other.value == value
        override fun hashCode(): Int = value.hashCode()
        override fun toString(): String = toJson()
    }

    fun asString(): String? = (this as? StringNode)?.value
    fun asBoolean(): Boolean? = (this as? BooleanNode)?.value
    fun asInt(): Long? = (this as? IntNode)?.value
    fun asDouble(): Double? = when (this) {
        is DoubleNode -> value
        is IntNode -> value.toDouble()
        else -> null
    }
    fun asByteArray(): ByteArray? = (this as? ByteArrayNode)?.value
    fun asArray(): Array<MPVNode>? = (this as? ArrayNode)?.value
    fun asMap(): Map<String, MPVNode>? = (this as? MapNode)?.value

    fun keys(): Set<String> = (this as? MapNode)?.value?.keys ?: emptySet()

    fun size(): Int = when (this) {
        is ArrayNode -> value.size
        is MapNode -> value.size
        is ByteArrayNode -> value.size
        is StringNode -> value.length
        else -> 0
    }

    fun isEmpty(): Boolean = size() == 0

    operator fun get(index: Int): MPVNode? =
        (this as? ArrayNode)?.value?.getOrNull(index)

    operator fun get(key: String): MPVNode? =
        (this as? MapNode)?.value?.get(key)

    fun toJson(): String = when (this) {
        None -> "null"
        is BooleanNode -> value.toString()
        is IntNode -> value.toString()
        is DoubleNode -> if (value.isFinite()) value.toString() else "null"
        is StringNode -> escapeJsonString(value)
        is ByteArrayNode -> "\"\""
        is ArrayNode -> value.joinToString(prefix = "[", postfix = "]") { it.toJson() }
        is MapNode -> value.entries.joinToString(prefix = "{", postfix = "}") { (k, v) ->
            "${escapeJsonString(k)}:${v.toJson()}"
        }
    }

    private fun escapeJsonString(raw: String): String = buildString(raw.length + 2) {
        append('"')
        for (ch in raw) {
            when (ch) {
                '\\' -> append("\\\\")
                '"' -> append("\\\"")
                '\b' -> append("\\b")
                '\u000C' -> append("\\f")
                '\n' -> append("\\n")
                '\r' -> append("\\r")
                '\t' -> append("\\t")
                else -> if (ch.code < 0x20) {
                    append("\\u%04x".format(ch.code))
                } else {
                    append(ch)
                }
            }
        }
        append('"')
    }
}
