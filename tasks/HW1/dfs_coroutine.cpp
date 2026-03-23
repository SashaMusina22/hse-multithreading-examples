#include <boost/coroutine2/all.hpp>
#include <iostream>
#include <vector>

using Graph = std::vector<std::vector<int>>;
using Coro = boost::coroutines2::coroutine<int>;

void dfs_impl(int v, const Graph& graph, std::vector<bool>& visited, Coro::push_type& yield) {
    if (visited[v]) return;
    
    visited[v] = true;
    yield(v);
    
    for (int next : graph[v]) {
        if (!visited[next]) {
            dfs_impl(next, graph, visited, yield);
        }
    }
}

Coro::pull_type dfs_coroutine(const Graph& graph) {
    return Coro::pull_type([&graph](Coro::push_type& yield) {
        std::vector<bool> visited(graph.size(), false);
        for (size_t i = 0; i < graph.size(); ++i) {
            if (!visited[i]) {
                dfs_impl(i, graph, visited, yield);
            }
        }
    });
}

int main() {
    std::cout << "Тестирование\n\n";
    
    std::cout << "1. Простой граф:\n";
    Graph graph1 = {{1, 2}, {3}, {4}, {}, {}};
    auto coro = dfs_coroutine(graph1);
    for (int v : coro) std::cout << v << " ";
    std::cout << "\n\n";
    
    std::cout << "2. Несвязный граф:\n";
    Graph graph2 = {{1}, {0}, {3}, {2}, {}};
    coro = dfs_coroutine(graph2);
    for (int v : coro) std::cout << v << " ";
    std::cout << "\n\n";
    
    std::cout << "3. Граф с циклом:\n";
    Graph graph3 = {{1}, {2}, {0}};
    coro = dfs_coroutine(graph3);
    for (int v : coro) std::cout << v << " ";
    std::cout << "\n\n";
    
    std::cout << "4. Прерывание после 3 вершин:\n";
    coro = dfs_coroutine(graph1);
    int count = 0;
    for (int v : coro) {
        std::cout << v << " ";
        if (++count >= 3) {
            std::cout << "(стоп)";
            break;
        }
    }
    std::cout << "\n\n";
    
    std::cout << "5. Граф с большим ветвлением:\n";
    Graph graph4 = {
        {1, 2, 3, 4}, 
        {5, 6}, 
        {7, 8}, 
        {9, 10}, 
        {11, 12},
        {}, {}, {}, {}, {}, {}, {}, {}
    };
    coro = dfs_coroutine(graph4);
    for (int v : coro) std::cout << v << " ";
    std::cout << "\n\n";
    
    return 0;
}