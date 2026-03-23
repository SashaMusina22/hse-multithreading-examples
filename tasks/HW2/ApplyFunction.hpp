#include <functional>
#include <thread>
#include <vector>
#include <algorithm>

template <typename T>
void ApplyFunction(std::vector<T>& data,
                   const std::function<void(T&)>& transform,
                   const int threadCount = 1)
{
    if (data.empty()) {
        return;
    }

    int actualThreadCount = std::max(1, threadCount);

    if (actualThreadCount > static_cast<int>(data.size())) {
        actualThreadCount = static_cast<int>(data.size());
    }

    if (actualThreadCount == 1) {
        for (T& element : data) {
            transform(element);
        }
        return;
    }

    std::vector<std::thread> threads;
    threads.reserve(actualThreadCount);

    const int totalSize = static_cast<int>(data.size());
    const int baseChunkSize = totalSize / actualThreadCount;
    const int remainder = totalSize % actualThreadCount;

    int start = 0;

    for (int i = 0; i < actualThreadCount; ++i) {
        const int currentChunkSize = baseChunkSize + (i < remainder ? 1 : 0);
        const int end = start + currentChunkSize;

        threads.emplace_back([start, end, &data, &transform]() {
            for (int j = start; j < end; ++j) {
                transform(data[j]);
            }
        });

        start = end;
    }

    for (std::thread& thread : threads) {
        thread.join();
    }
}