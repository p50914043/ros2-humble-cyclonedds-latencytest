# 时间戳信息（秒）
float64 timestamp_sec

# 序列号
uint64 sequence_number

# 消息大小（字节）
uint32 message_size

# 填充数据（用于控制消息总大小）
uint8[2500000] payload
