#pragma once

#include "mpsc_queue.hpp"
#include <string>
#include <vector>
#include <optional>

class ConsumerNode {
public:
    ConsumerNode(const std::string& shm_path);
    std::optional<std::vector<char>> receive(uint32_t interested_type = 0);

    ~ConsumerNode();

    ConsumerNode(const ConsumerNode&) = delete;
    ConsumerNode& operator=(const ConsumerNode&) = delete;

private:
    std::vector<char> read_split_message(uint32_t read_pos, uint32_t header_size, 
                                         uint32_t total_size, uint32_t length);
    
    int m_shm_fd;
    size_t m_queue_size;
    QueueMeta* m_meta;
    char* m_buffer;
};