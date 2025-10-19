//Bondar Mykola-Oleh Variant 3: none_of
//C++ 20, g++ 13.1.0, Release (-O3)
#include <iostream>
#include <vector>
#include <algorithm>
#include <execution>
#include <random>
#include <thread>
#include <chrono>
#include <mutex>
#include <locale>
using namespace std;


template <typename Func>
auto measure_time(Func&& func) {
    auto start = chrono::high_resolution_clock::now();
    auto result = func();
    auto end = chrono::high_resolution_clock::now();
    chrono::duration<double, milli> duration = end - start;
    return pair(result, duration.count());
}


bool none_of_parallel(const vector<int>& data, int K, auto pred) {
    int n = (int)data.size();
    vector<thread> threads;
    vector<bool> results(K, true);
    int chunk = n / K;

    mutex mtx;
    bool stop_flag = false;

    for (int t = 0; t < K; ++t) {
        int start = t * chunk;
        int end = (t == K - 1 ? n : start + chunk);

        threads.emplace_back([&, t, start, end]() {
            for (int i = start; i < end && !stop_flag; ++i) {
                if (pred(data[i])) {
                    lock_guard<mutex> lock(mtx);
                    stop_flag = true;
                    results[t] = false;
                    return;
                }
            }
            });
    }

    for (auto& th : threads)
        th.join();

    return all_of(results.begin(), results.end(), [](bool x) { return x; });
}


vector<int> generate_data(size_t n) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> dist(0, 1000);
    vector<int> v(n);
    for (auto& x : v)
        x = dist(gen);
    return v;
}

int main() {
	setlocale(LC_ALL, "ukr");
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cout << "=== Варіант №3: none_of ===\n";
    cout << "Компілятор: g++ 13.1.0, C++20, Release (-O3)\n\n";

    vector<size_t> sizes = { 1'000'000, 10'000'000, 50'000'000 };
    unsigned hw_threads = thread::hardware_concurrency();
    cout << "Кількість потоків процесора: " << hw_threads << "\n\n";

    for (size_t n : sizes) {
        cout << "--- Розмір послідовності: " << n << " ---\n";
        vector<int> data = generate_data(n);

        auto pred = [](int x) { return x % 97 == 0; };

        auto [res1, t1] = measure_time([&]() {
            return none_of(data.begin(), data.end(), pred);
            });
        cout << "Без політики: " << t1 << " мс\n";

        auto [res2, t2] = measure_time([&]() {
            return none_of(execution::seq, data.begin(), data.end(), pred);
            });
        auto [res3, t3] = measure_time([&]() {
            return none_of(execution::par, data.begin(), data.end(), pred);
            });
        auto [res4, t4] = measure_time([&]() {
            return none_of(execution::par_unseq, data.begin(), data.end(), pred);
            });

        cout << "seq: " << t2 << " мс | par: " << t3 << " мс | par_unseq: " << t4 << " мс\n";

        cout << "\nK\tЧас (мс)\n";
        cout << "------------------\n";

        double best_time = 1e9;
        int best_K = 1;

        for (int K : {1, 2, 4, 8, 16, 32}) {
            if (K > (int)n) break;
            auto [res5, t5] = measure_time([&]() {
                return none_of_parallel(data, K, pred);
                });
            cout << K << "\t" << t5 << "\n";
            if (t5 < best_time) {
                best_time = t5;
                best_K = K;
            }
        }

        cout << "\nНайкраще K = " << best_K
            << " (≈ " << hw_threads << " потоків CPU)\n";
        cout << "Мінімальний час: " << best_time << " мс\n\n";
    }

    cout << "=== Завершено ===\n";
    return 0;
}
