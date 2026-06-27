#include <iostream>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <thread>
#include <queue>

class ThreadPool {
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex mtx;
    std::condition_variable cv;
    bool stop;

public:
    ThreadPool(size_t numWorkers) : stop(false) {
        for (int i=1;i<=numWorkers;i++) {
            workers.emplace_back(
                [this] {
                    while (true) {
                        std::function<void()> task;
                        {
                            std::unique_lock<std::mutex> lock(mtx);
                            cv.wait(lock, [this] {return stop || !tasks.empty();});
                            if (stop && tasks.empty()) {
                                break;
                            }
                            task = std::move(tasks.front());
                            tasks.pop();
                        }
                        task();
                    }
                }
            );
        }
    }
    ThreadPool(const ThreadPool& other) = delete;
    ThreadPool& operator=(const ThreadPool& other) = delete;
    void enqueue(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(mtx);

            if (stop)
                throw std::runtime_error("enqueue on stopped ThreadPool");

            tasks.emplace(std::move(task));
        }
    }
    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            stop = true;
        }
        cv.notify_all();
        for (auto& worker : workers) {
            worker.join();
        }
    }

};

int main() {

    ThreadPool pool(8);

    std::mutex mtx;

    for (int i=1;i<=20;i++) {
        pool.enqueue([i, &mtx](){
            {
                std::lock_guard<std::mutex> lock(mtx);
                std::cout<<"executing task number "<<i<<std::endl;
            }
        });
    }


    return 0;
}