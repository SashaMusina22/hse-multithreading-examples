#include <benchmark/benchmark.h>
#include <functional>
#include <vector>
#include "ApplyFunction.hpp"

static void BM_SingleThread_LightWork(benchmark::State& state)
{
    std::function<void(int&)> transform = [](int& x) {
        x += 1;
    };

    for (auto _ : state) {
        std::vector<int> data(state.range(0), 1);
        ApplyFunction(data, transform, 1);
        benchmark::DoNotOptimize(data);
    }
}

static void BM_MultiThread_LightWork(benchmark::State& state)
{
    std::function<void(int&)> transform = [](int& x) {
        x += 1;
    };

    for (auto _ : state) {
        std::vector<int> data(state.range(0), 1);
        ApplyFunction(data, transform, 4);
        benchmark::DoNotOptimize(data);
    }
}

static void BM_SingleThread_HeavyWork(benchmark::State& state)
{
    std::function<void(int&)> transform = [](int& x) {
        int acc = x;
        for (int i = 0; i < 10000; ++i) {
            acc += (i % 7);
            acc ^= (i * 31);
            acc %= 1000003;
        }
        x = acc;
    };

    for (auto _ : state) {
        std::vector<int> data(state.range(0), 1);
        ApplyFunction(data, transform, 1);
        benchmark::DoNotOptimize(data);
    }
}

static void BM_MultiThread_HeavyWork(benchmark::State& state)
{
    std::function<void(int&)> transform = [](int& x) {
        int acc = x;
        for (int i = 0; i < 10000; ++i) {
            acc += (i % 7);
            acc ^= (i * 31);
            acc %= 1000003;
        }
        x = acc;
    };

    for (auto _ : state) {
        std::vector<int> data(state.range(0), 1);
        ApplyFunction(data, transform, 4);
        benchmark::DoNotOptimize(data);
    }
}

BENCHMARK(BM_SingleThread_LightWork)->Arg(100)->Arg(1000)->Arg(10000);
BENCHMARK(BM_MultiThread_LightWork)->Arg(100)->Arg(1000)->Arg(10000);

BENCHMARK(BM_SingleThread_HeavyWork)->Arg(10000)->Arg(100000);
BENCHMARK(BM_MultiThread_HeavyWork)->Arg(10000)->Arg(100000);

BENCHMARK_MAIN();