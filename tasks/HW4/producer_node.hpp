#pragma once

#include "mpsc_queue.hpp"
#include <string>

class ProducerNode {
public:
    ProducerNode(const std::string& shm_path, size_t queue_size);
    
    bool send(uint32_t type, const void* data, uint32_t length);
    
    ~ProducerNode();

    ProducerNode(const ProducerNode&) = delete;
    ProducerNode& operator=(const ProducerNode&) = delete;

private:
    bool has_space(uint32_t write_pos, uint32_t read_pos, uint32_t needed) const;
    bool write_split_message(uint32_t write_pos, uint32_t space_to_end, 
                            uint32_t type, const void* data, uint32_t length);
    
    std::string m_shm_path;
    size_t m_queue_size;
    int m_shm_fd;
    QueueMeta* m_meta;
    char* m_buffer;
};