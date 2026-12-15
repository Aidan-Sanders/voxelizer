#pragma once

#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <atomic>

class thread_pool {
public:
  explicit thread_pool(size_t num_threads);
  ~thread_pool();

  // Submit a task returning a future
  template<typename Func, typename... Args>
  auto enqueue(Func&& f, Args&&... args)
    -> std::future<typename std::invoke_result_t<Func, Args...>>;

private:
  std::vector<std::thread> workers;
  std::queue<std::function<void()>> tasks;

  std::mutex queue_mutex;
  std::condition_variable condition;
  std::atomic<bool> stop;
};

// ---- Implementation ----

inline thread_pool::thread_pool(size_t num_threads) : stop(false) {
  for (size_t i = 0; i < num_threads; ++i) {
    workers.emplace_back([this] {
      while (true) {
        std::function<void()> task;
        {
          std::unique_lock<std::mutex> lock(queue_mutex);
          condition.wait(lock, [this] { return stop || !tasks.empty(); });
          if (stop && tasks.empty()) return;
          task = std::move(tasks.front());
          tasks.pop();
        }
        task();
      }
    });
  }
}

inline thread_pool::~thread_pool() {
  stop = true;
  condition.notify_all();
  for (std::thread& worker : workers) {
    if (worker.joinable()) worker.join();
  }
}

template<typename Func, typename... Args>
auto thread_pool::enqueue(Func&& f, Args&&... args)
  -> std::future<typename std::invoke_result_t<Func, Args...>>
{
  using return_type = typename std::invoke_result_t<Func, Args...>;
  auto task = std::make_shared<std::packaged_task<return_type()>>(
    std::bind(std::forward<Func>(f), std::forward<Args>(args)...)
  );

  std::future<return_type> res = task->get_future();
  {
    std::lock_guard<std::mutex> lock(queue_mutex);
    tasks.emplace([task]() { (*task)(); });
  }
  condition.notify_one();
  return res;
}
