#include "consumer_node.hpp"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <stdexcept>
#include <iostream>
#include <algorithm>

ConsumerNode::ConsumerNode(const std::string& shm_path) 
    : m_shm_fd(-1)
    , m_queue_size(0)
    , m_meta(nullptr)
    , m_buffer(nullptr) {
    
    m_shm_fd = shm_open(shm_path.c_str(), O_RDWR, 0666);
    if (m_shm_fd == -1) {
        throw std::runtime_error("shm_open failed: " + std::string(strerror(errno)));
    }
    
    struct stat st;
    if (fstat(m_shm_fd, &st) == -1) {
        close(m_shm_fd);
        throw std::runtime_error("fstat failed: " + std::string(strerror(errno)));
    }
    m_queue_size = st.st_size;
    
    void* ptr = mmap(nullptr, m_queue_size, PROT_READ | PROT_WRITE, MAP_SHARED, m_shm_fd, 0);
    if (ptr == MAP_FAILED) {
        close(m_shm_fd);
        throw std::runtime_error("mmap failed: " + std::string(strerror(errno)));
    }
    
    m_meta = static_cast<QueueMeta*>(ptr);
    m_buffer = reinterpret_cast<char*>(m_meta + 1);
    
    if (m_meta->version != MPSC_QUEUE_VERSION) {
        munmap(m_meta, m_queue_size);
        close(m_shm_fd);
        throw std::runtime_error("Protocol version mismatch");
    }
}

std::vector<char> ConsumerNode::read_split_message(uint32_t read_pos, uint32_t header_size,
                                                   uint32_t total_size, uint32_t length) {
    std::vector<char> result(length);
    uint32_t data_start = (read_pos + header_size) % m_meta->capacity;
    uint32_t first_part = std::min(length, m_meta->capacity - data_start);
    
    if (first_part > 0) {
        memcpy(result.data(), m_buffer + data_start, first_part);
    }
    
    uint32_t second_part = length - first_part;
    if (second_part > 0) {
        memcpy(result.data() + first_part, m_buffer, second_part);
    }
    
    return result;
}

std::optional<std::vector<char>> ConsumerNode::receive(uint32_t interested_type) {
    while (true) {
        uint32_t read_pos = m_meta->read_pos.load(std::memory_order_acquire);
        uint32_t write_pos = m_meta->write_pos.load(std::memory_order_acquire);
        
        if (read_pos == write_pos) {
            return std::nullopt;
        }
        
        uint32_t space_to_end = m_meta->capacity - read_pos;
        uint32_t header_size = sizeof(MessageHeader);
        
        MessageHeader header;
        memcpy(&header, m_buffer + read_pos, header_size);
        
        uint32_t total_size = header_size + header.length;
        
        if (space_to_end >= total_size) {
            if (read_pos < write_pos && read_pos + total_size > write_pos) {
                return std::nullopt;
            }
        } else {
            uint32_t second_part_size = total_size - space_to_end;
            if (second_part_size > write_pos) {
                return std::nullopt;
            }
        }
        
        uint32_t new_read_pos = (read_pos + total_size) % m_meta->capacity;
        
        if (interested_type == 0 || header.type == interested_type) {
            std::vector<char> result;
            if (space_to_end >= total_size) {
                result.resize(header.length);
                memcpy(result.data(), m_buffer + read_pos + header_size, header.length);
            } else {
                result = read_split_message(read_pos, header_size, total_size, header.length);
            }
            m_meta->read_pos.store(new_read_pos, std::memory_order_release);
            return result;
        } else {
            m_meta->read_pos.store(new_read_pos, std::memory_order_release);
        }
    }
}

ConsumerNode::~ConsumerNode() {
    if (m_meta != nullptr && m_meta != MAP_FAILED) {
        munmap(m_meta, m_queue_size);
    }
    if (m_shm_fd != -1) {
        close(m_shm_fd);
    }
}