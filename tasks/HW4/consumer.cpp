#include "consumer_node.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <csignal>
#include <atomic>

std::atomic<bool> running{true};

void signal_handler(int) {
    running = false;
}

int main(int argc, char* argv[]) {
    uint32_t interested_type = 0;
    uint64_t received_count = 0;
    uint64_t filtered_count = 0;
    
    if (argc > 1) {
        interested_type = std::stoi(argv[1]);
    }
    
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    try {
        ConsumerNode consumer("/my_mpsc_queue");
        
        std::cout << "Consumer started. ";
        if (interested_type != 0) {
            std::cout << "Interested only in type " << interested_type << " messages.";
        } else {
            std::cout << "Showing all messages.";
        }
        std::cout << std::endl;
        std::cout << "Press Ctrl+C to exit" << std::endl;
        
        while (running) {
            auto msg = consumer.receive(interested_type);
            if (msg) {
                std::cout << "Received: " << std::string(msg->begin(), msg->end()) << std::endl;
                received_count++;
            } else {
                filtered_count++;
                if (filtered_count % 100 == 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
            }
        }
        
        std::cout << "\nConsumer shutting down." << std::endl;
        std::cout << "Total messages received: " << received_count << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}