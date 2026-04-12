#include <arrow/buffer.h>

#include "compressor.h"
#include "decompressor.h"
#include "macros.h"
#include "header.h"

#include "pod5_format/types.h"
#include "pod5_format/read_table_utils.h"
#include "pdz_writer_state.h"
#include "../../../../src/c++/lib-682-nanopore-compression/c++/src/definitions/unconditional286/unconditional286_api.hpp"

#ifdef IS_BENCHMARKING
#include "split_benchmarker.h"
#include <chrono>
using Clock = std::chrono::steady_clock;
#endif

// TODO: Use SampleType instead of int16_t
namespace pdz {

// TODO: FIXME: do not create a compressor every time, use a singleton and create it on library initialization

pod5::Status decompress_signal(
    gsl::span<std::uint8_t const> const & compressed_bytes,
    arrow::MemoryPool * pool,
    gsl::span<std::int16_t> const & destination,
    pdz::PDZReaderState & state)
{
    #ifdef IS_BENCHMARKING
    const auto t_start = Clock::now();
    #endif

    Unconditional286CompressorSSE::decode(compressed_bytes.data(), destination.data());
    #ifdef IS_BENCHMARKING
    const auto t_end = Clock::now();
    const auto elapsed = t_end - t_start;
    pdz::split_benchmarker::SplitBenchmarker::add_time(elapsed);
    #endif

    return pod5::Status::OK();
}

arrow::Result<std::size_t> compress_signal(
    gsl::span<std::int16_t const> const & samples,
    arrow::MemoryPool * pool,
    gsl::span<std::uint8_t> const & destination,
    pod5::ReadData const & read_data,
    bool is_last_batch,
    pdz::PDZWriterState & state)
{
    #ifdef IS_BENCHMARKING
    const auto t_start = Clock::now();
    #endif
    const auto final_size = Unconditional286CompressorSSE::encode(samples.data(), samples.size(), destination.data());
    #ifdef IS_BENCHMARKING
    const auto t_end = Clock::now();
    pdz::split_benchmarker::SplitBenchmarker::add_time(t_end - t_start);
    #endif

    return arrow::Result<std::size_t>(final_size);
}

arrow::Result<std::shared_ptr<arrow::Buffer>> compress_signal(
    gsl::span<std::int16_t const> const & samples,
    arrow::MemoryPool * pool,
    pod5::ReadData const & read_data,
    bool is_last_batch,
    pdz::PDZWriterState & state)
{
    //Unconditional286VbSerial
    const auto compression_bound = Unconditional286CompressorSSE::encode_bound(samples.size());
    ARROW_ASSIGN_OR_RAISE(
        std::shared_ptr<arrow::ResizableBuffer> out,
        arrow::AllocateResizableBuffer(compression_bound, pool));

    ARROW_ASSIGN_OR_RAISE(
        auto final_size,
        pdz::compress_signal(samples, pool, gsl::make_span(out->mutable_data(), out->size()), read_data, is_last_batch, state));

    ARROW_RETURN_NOT_OK(out->Resize(final_size));
    return out;
}
};
