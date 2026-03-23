#include "producer_node.hpp"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <stdexcept>
#include <iostream>

ProducerNode::ProducerNode(const std::string& shm_path, size_t queue_size) 
    : m_shm_path(shm_path)
    , m_queue_size(queue_size)
    , m_shm_fd(-1)
    , m_meta(nullptr)
    , m_buffer(nullptr) {
    
    m_shm_fd = shm_open(shm_path.c_str(), O_CREAT | O_RDWR, 0666);
    if (m_shm_fd == -1) {
        throw std::runtime_error("shm_open failed: " + std::string(strerror(errno)));
    }
    
    if (ftruncate(m_shm_fd, queue_size) == -1) {
        close(m_shm_fd);
        shm_unlink(shm_path.c_str());
        throw std::runtime_error("ftruncate failed: " + std::string(strerror(errno)));
    }
    
    void* ptr = mmap(nullptr, queue_size, PROT_READ | PROT_WRITE, MAP_SHARED, m_shm_fd, 0);
    if (ptr == MAP_FAILED) {
        close(m_shm_fd);
        shm_unlink(shm_path.c_str());
        throw std::runtime_error("mmap failed: " + std::string(strerror(errno)));
    }
    
    m_meta = static_cast<QueueMeta*>(ptr);
    m_buffer = reinterpret_cast<char*>(m_meta + 1);
    
    m_meta->version = MPSC_QUEUE_VERSION;
    m_meta->capacity = queue_size - sizeof(QueueMeta);
    m_meta->write_pos.store(0, std::memory_order_relaxed);
    m_meta->read_pos.store(0, std::memory_order_relaxed);
}

bool ProducerNode::has_space(uint32_t write_pos, uint32_t read_pos, uint32_t needed) const {
    if (write_pos >= read_pos) {
        uint32_t free_space = (m_meta->capacity - write_pos) + read_pos;
        return free_space >= needed;
    } else {
        return (read_pos - write_pos) >= needed;
    }
}

bool ProducerNode::write_split_message(uint32_t write_pos, uint32_t space_to_end,
                                      uint32_t type, const void* data, uint32_t length) {
    uint32_t header_size = sizeof(MessageHeader);
    uint32_t first_part = space_to_end - header_size; 
    
    if (first_part > length) {
        first_part = length;
    }
    
    MessageHeader* header = reinterpret_cast<MessageHeader*>(m_buffer + write_pos);
    header->type = type;
    header->length = length; 
    
    memcpy(header + 1, data, first_part);
    
    uint32_t second_part = length - first_part;
    if (second_part > 0) {
        memcpy(m_buffer, static_cast<const char*>(data) + first_part, second_part);
    }
    
    return true;
}

bool ProducerNode::send(uint32_t type, const void* data, uint32_t length) {
    uint32_t total_size = sizeof(MessageHeader) + length;
    
    if (total_size > m_meta->capacity) {
        std::cerr << "Message too large: " << total_size << " > " << m_meta->capacity << std::endl;
        return false;
    }
    
    uint32_t write_pos = m_meta->write_pos.load(std::memory_order_relaxed);
    uint32_t new_write_pos;
    bool success = false;
    
    do {
        uint32_t read_pos = m_meta->read_pos.load(std::memory_order_acquire);
        
        if (!has_space(write_pos, read_pos, total_size)) {
            return false;
        }
        
        uint32_t space_to_end = m_meta->capacity - write_pos;
        
        if (space_to_end >= total_size) {
            new_write_pos = (write_pos + total_size) % m_meta->capacity;
        } else {
            new_write_pos = total_size - space_to_end;
        }
        
        success = m_meta->write_pos.compare_exchange_weak(
            write_pos, new_write_pos,
            std::memory_order_release,
            std::memory_order_relaxed);
            
    } while (!success);
    
    uint32_t space_to_end = m_meta->capacity - write_pos;
    
    if (space_to_end >= total_size) {
        MessageHeader* header = reinterpret_cast<MessageHeader*>(m_buffer + write_pos);
        header->type = type;
        header->length = length;
        memcpy(header + 1, data, length);
    } else {
        write_split_message(write_pos, space_to_end, type, data, length);
    }
    
    return true;
}

ProducerNode::~ProducerNode() {
    if (m_meta != nullptr && m_meta != MAP_FAILED) {
        munmap(m_meta, m_queue_size);
    }
    if (m_shm_fd != -1) {
        close(m_shm_fd);
    }
}