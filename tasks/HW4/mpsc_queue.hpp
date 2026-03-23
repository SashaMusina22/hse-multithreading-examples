#pragma once

#include <atomic>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <optional>
#include <string>

constexpr uint32_t MPSC_QUEUE_VERSION = 1;

struct MessageHeader {
    uint32_t type;
    uint32_t length;
};

struct QueueMeta {
    uint32_t version;
    uint32_t capacity;
    std::atomic<uint32_t> write_pos;
    std::atomic<uint32_t> read_pos;
    
    QueueMeta() : version(MPSC_QUEUE_VERSION), capacity(0), write_pos(0), read_pos(0) {}
};

inline size_t buffer_size(size_t total_size) {
    return total_size - sizeof(QueueMeta);
}