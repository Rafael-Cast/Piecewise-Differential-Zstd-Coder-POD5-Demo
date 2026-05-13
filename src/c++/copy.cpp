#include <boost/filesystem.hpp>
#include <cstring>
#include <iostream>
#include <unistd.h>
#include <stdexcept>

#include "pod5_format/c_api.h"
#include "pod5_management_utils.h"

typedef struct 
{
	std::string in_filename, out_filename;
	CompressionOption comp_opt;
} copy_cli_args;

static void print_usage(const char *program_name, std::ostream &stream)
{
	stream << "Usage:\n"
	       << "  " << program_name
	       << " <input_file> <output_file> [--VBZ|--PDZ|--uncompressed]\n\n"
	       << "Options:\n"
	       << "  --VBZ            Write output with VBZ signal compression\n"
	       << "  --PDZ            Write output with PDZ signal compression\n"
	       << "  --uncompressed   Write output with uncompressed signal data\n"
	       << "  -h, --help       Show this help message and exit\n\n"
	       << "If no compression option is provided, the default signal compression is used.\n";
}

static void exit_with_usage_error(const char *program_name, const char *message)
{
	std::cerr << message << "\n\n";
	print_usage(program_name, std::cerr);
	exit(EXIT_FAILURE);
}

copy_cli_args parse_args(int argc, char **argv, char *curr_dir)
{
	copy_cli_args res;

	if ((argc > 1) && ((strcmp(argv[1], "--help") == 0) || (strcmp(argv[1], "-h") == 0)))
	{
		print_usage(argv[0], std::cout);
		exit(EXIT_SUCCESS);
	}

	if (argc > 4)
	{
		std::cerr << "Ignoring extra arguments (only input, output, and one compression option are used)\n";
	}
	if (argc == 1)
	{
		exit_with_usage_error(argv[0], "No input file specified");
	}
	if (argc == 2)
	{
		exit_with_usage_error(argv[0], "No output file specified");
	}
	res.comp_opt = DEFAULT_SIGNAL_COMPRESSION;
	if (argc >= 4)
	{
		if (strcmp(argv[3], "--VBZ") == 0)
		{
			res.comp_opt = VBZ_SIGNAL_COMPRESSION;
		}
		else if (strcmp(argv[3], "--uncompressed") == 0)
		{
			res.comp_opt = UNCOMPRESSED_SIGNAL;
		}
		else if (strcmp(argv[3], "--PDZ") == 0)
		{
			res.comp_opt = PDZ_SIGNAL_COMPRESSION;
		}
		else
		{
			exit_with_usage_error(
				argv[0],
				"Incorrect compression method; expected --VBZ, --PDZ, or --uncompressed");
		}
	}
	
	res.in_filename = argv[1];
	res.out_filename = argv[2];
	if (is_path_relative(res.in_filename))
		res.in_filename = std::string(curr_dir) + '/' + res.in_filename;
	if (is_path_relative(res.out_filename))
		res.out_filename = std::string(curr_dir) + '/' + res.out_filename;
	return res;
}

int main(int argc, char **argv)
{

	char *curr_dir = alloc_and_get_curr_dir_name();

	pore_type_cache = std::make_unique<std::map<std::string, int16_t>>();
	if (pore_type_cache == nullptr)
	{
		EXIT_PROGRAM_ON_FAIL(nullptr, nullptr)
	}

	run_info_id_map = std::make_unique<std::map<int16_t, int16_t>>();
	if (run_info_id_map == nullptr)
	{
		EXIT_PROGRAM_ON_FAIL(nullptr, nullptr)
	}
	

	auto args = parse_args(argc, argv, curr_dir);//FIXME: memory leak on curr_dir if parse fails

	Pod5FileReader_t *reader;
	Pod5FileWriter_t *writer;
	const Pod5WriterOptions_t writer_options = {0, args.comp_opt, 0, 0};

	pod5_init();

	reader = pod5_open_file(args.in_filename.data());
	EXIT_PROGRAM_ON_FAIL(reader, nullptr)

	if (boost::filesystem::exists(boost::filesystem::path(args.out_filename.data())))
	{
		remove(args.out_filename.data());
	}

	writer = pod5_create_file(args.out_filename.data(), "Python API", &writer_options);
	EXIT_PROGRAM_ON_FAIL(reader, writer)
	size_t batch_count;
	LOG_PROGRAM_ERROR(pod5_get_read_batch_count(&batch_count, reader))

	run_info_index_t file_run_info_count;
	LOG_PROGRAM_ERROR(pod5_get_file_run_info_count(reader, &file_run_info_count))
	for (run_info_index_t i = 0; i < file_run_info_count; i++)
	{
		RunInfoDictData_t *run_info_struct;
		pod5_get_file_run_info(reader, i, &run_info_struct);
		LOG_PROGRAM_ERROR(pod5_add_run_info_wrapped(i, writer, run_info_struct))
		pod5_free_run_info(run_info_struct);
	}

	for (size_t current_batch_idx = 0; current_batch_idx < batch_count; current_batch_idx++)
	{
		Pod5ReadRecordBatch_t *current_batch;
		LOG_PROGRAM_ERROR(pod5_get_read_batch(&current_batch, reader, current_batch_idx))
		size_t batch_row_count;
		LOG_PROGRAM_ERROR(pod5_get_read_batch_row_count(&batch_row_count, current_batch))
		ReadBatchRowInfo_t read_record_batch_array[batch_row_count]; // For large batches this could cause a stack overflow. Should push data to heap
		size_t sample_count[batch_row_count];
		int16_t *signal[batch_row_count];

		for (size_t current_batch_row = 0; current_batch_row < batch_row_count;
			 current_batch_row++)
		{
			// Load ReadBatchRowInfo to memory
			uint16_t read_table_version;
			LOG_PROGRAM_ERROR(pod5_get_read_batch_row_info_data(
				current_batch, current_batch_row, READ_BATCH_ROW_INFO_VERSION,
				&read_record_batch_array[current_batch_row], &read_table_version));

			LOG_PROGRAM_ERROR(pod5_get_read_complete_sample_count(
				reader, current_batch, current_batch_row,
				&sample_count[current_batch_row]))

			signal[current_batch_row] = // FIXME: POD5 already alloc's memory...
				(int16_t *)malloc(sizeof(int16_t) * sample_count[current_batch_row]);
			LOG_PROGRAM_ERROR(pod5_get_read_complete_signal(
				reader, current_batch, current_batch_row,
				sample_count[current_batch_row], signal[current_batch_row]))
		}

		uint32_t signal_length[batch_row_count];
		for (size_t i = 0; i < batch_row_count; i++)
		{
			signal_length[i] = sample_count[i];
		}

		static ReadBatchRowInfoArray_t flattened_array;
		transform_read_data_batch_array(read_record_batch_array, batch_row_count, current_batch, writer, &flattened_array);
		LOG_PROGRAM_ERROR(pod5_add_reads_data(
			writer, batch_row_count, READ_BATCH_ROW_INFO_VERSION, &flattened_array,
			const_cast<const int16_t **>(signal), signal_length))

		free_batch_array(&flattened_array);

		for (size_t i = 0; i < batch_row_count; i++)
		{
			free(signal[i]);
		}
		LOG_PROGRAM_ERROR(pod5_free_read_batch(current_batch))
	}

	free(curr_dir);
	release_pod5_resources(reader, writer);
	return EXIT_SUCCESS;
}
