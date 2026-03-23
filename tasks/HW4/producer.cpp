#include "producer_node.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

int main() {
    try {
        ProducerNode producer("/my_mpsc_queue", 64); 
        
        std::cout << "Producer started. Enter messages to send (type 'quit' to exit):" << std::endl;
        
        std::string message;
        uint32_t type = 1;
        
        while (std::getline(std::cin, message)) {
            if (message == "quit") {
                break;
            }
            
            if (producer.send(type, message.data(), message.size())) {
                std::cout << "Sent (type " << type << "): " << message << std::endl;
            } else {
                std::cout << "Queue is full! Message not sent." << std::endl;
            }
            
            type = (type == 1) ? 2 : 1;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}