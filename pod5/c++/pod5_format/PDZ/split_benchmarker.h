#pragma once
#ifdef IS_BENCHMARKING
#include <chrono>
#include <vector>

namespace pdz {
namespace split_benchmarker {

class SplitBenchmarker
{
public:
    SplitBenchmarker() = delete;
    SplitBenchmarker(const SplitBenchmarker&) = delete;
    SplitBenchmarker& operator=(const SplitBenchmarker&) = delete;

    static void init();

    inline static void add_time(std::chrono::nanoseconds d)
    {
        get_history().push_back(d);
    }

    using const_iterator = std::vector<std::chrono::nanoseconds>::const_iterator;

    inline static const_iterator begin()  { return get_history().cbegin(); }
    inline static const_iterator end()    { return get_history().cend();   }
    inline static std::size_t size()      { return get_history().size();   }

private:
    static std::vector<std::chrono::nanoseconds>& get_history()
    {
        static std::vector<std::chrono::nanoseconds> history;
        return history;
    }
};

inline void SplitBenchmarker::init()
{
    get_history().reserve(4000000);
}

} // namespace split_benchmarker
} // namespace pdz
#endif